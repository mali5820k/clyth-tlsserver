// SPDX-FileCopyrightText: 2026 Muhammad H. Ali
// SPDX-License-Identifier: MIT
// Sign only the RFC 8446 server CertificateVerify structure for a SHA-256
// transcript digest supplied on the private pipe. No socket or path-based IPC.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/rsa.h>
#include <openssl/x509.h>
#include <stdio.h>
#include <string.h>

static int no_password(char *buf, int size, int rwflag, void *data) {
    (void)buf; (void)size; (void)rwflag; (void)data;
    return 0;
}

static int sign_finished_transcript(EVP_PKEY *key, const unsigned char hash[32]) {
    static const char context[] = "TLS 1.3, server CertificateVerify";
    unsigned char spaces[64], signature[512], length[2];
    memset(spaces, 0x20, sizeof spaces);
    size_t size = sizeof signature;
    EVP_MD_CTX *md = EVP_MD_CTX_new();
    EVP_PKEY_CTX *params = NULL;
    int ok = md && EVP_DigestSignInit(md, &params, EVP_sha256(), NULL, key) == 1 &&
             EVP_PKEY_CTX_set_rsa_padding(params, RSA_PKCS1_PSS_PADDING) > 0 &&
             EVP_PKEY_CTX_set_rsa_mgf1_md(params, EVP_sha256()) > 0 &&
             EVP_PKEY_CTX_set_rsa_pss_saltlen(params, 32) > 0 &&
             EVP_DigestSignUpdate(md, spaces, sizeof spaces) == 1 &&
             EVP_DigestSignUpdate(md, context, sizeof context) == 1 &&
             EVP_DigestSignUpdate(md, hash, 32) == 1 &&
             EVP_DigestSignFinal(md, signature, &size) == 1;
    EVP_MD_CTX_free(md);
    if (!ok || size < 256 || size > sizeof signature) return 0;
    length[0] = (unsigned char)(size >> 8);
    length[1] = (unsigned char)size;
    return fwrite(length, 1, 2, stdout) == 2 &&
           fwrite(signature, 1, size, stdout) == size && fflush(stdout) == 0;
}

static int serve(const char *private_path, const char *certificate_path) {
    struct rlimit no_core = {0, 0};
    sigset_t timeout_signal;
    sigemptyset(&timeout_signal);
    sigaddset(&timeout_signal, SIGALRM);
    if (setrlimit(RLIMIT_CORE, &no_core) || prctl(PR_SET_DUMPABLE, 0L) ||
        signal(SIGALRM, SIG_DFL) == SIG_ERR || sigprocmask(SIG_UNBLOCK, &timeout_signal, NULL)) return 1;
    FILE *key_file = fopen(private_path, "rb");
    if (!key_file) return 1;
    EVP_PKEY *key = PEM_read_PrivateKey(key_file, NULL, no_password, NULL);
    fclose(key_file);
    FILE *leaf_file = fopen(certificate_path, "rb");
    X509 *leaf = leaf_file ? d2i_X509_fp(leaf_file, NULL) : NULL;
    int complete = leaf_file && fgetc(leaf_file) == EOF && !ferror(leaf_file);
    if (leaf_file) fclose(leaf_file);
    int ready = key && leaf && complete && EVP_PKEY_is_a(key, "RSA") &&
                EVP_PKEY_get_bits(key) >= 2048 && EVP_PKEY_get_bits(key) <= 4096 &&
                X509_check_private_key(leaf, key) == 1;
    X509_free(leaf);
    int result = 1;
    if (ready && fputc(1, stdout) == 1 && fflush(stdout) == 0) {
        unsigned char hash[32];
        size_t count;
        while ((count = fread(hash, 1, sizeof hash, stdin)) == sizeof hash) {
            // One outstanding fixed-size operation on this worker's private
            // pipes. A local provider that fails to finish loses its owner.
            alarm(2);
            int ok = sign_finished_transcript(key, hash);
            alarm(0);
            if (!ok) goto done;
        }
        result = count == 0 && !ferror(stdin) ? 0 : 1;
    }
done:
    EVP_PKEY_free(key);
    return result;
}

static int private_pipe(int pair[2]) {
    if (pipe2(pair, O_CLOEXEC)) return -1;
    for (unsigned i = 0; i < 2; ++i) {
        if (pair[i] <= STDERR_FILENO) {
            int copy = fcntl(pair[i], F_DUPFD_CLOEXEC, 10);
            if (copy < 0) return -1;
            close(pair[i]);
            pair[i] = copy;
        }
    }
    return 0;
}

// The existing HTTP supervisor owns and waits for its workers. A Linux
// subreaper additionally collects their signer children, including children
// orphaned by forced worker loss. Request distribution stays in SO_REUSEPORT.
static int supervise(char **command) {
    if (prctl(PR_SET_CHILD_SUBREAPER, 1L)) return 1;
    sigset_t watched, previous;
    sigemptyset(&watched);
    int signals[] = {SIGCHLD, SIGTERM, SIGINT, SIGHUP};
    for (size_t i = 0; i < sizeof signals / sizeof signals[0]; ++i) {
        sigaddset(&watched, signals[i]);
        if (signal(signals[i], SIG_DFL) == SIG_ERR) return 1;
    }
    if (sigprocmask(SIG_BLOCK, &watched, &previous)) return 1;
    pid_t parent = getpid(), group = fork();
    if (group < 0) return 1;
    if (group == 0) {
        if (prctl(PR_SET_PDEATHSIG, SIGKILL) || getppid() != parent ||
            sigprocmask(SIG_SETMASK, &previous, NULL)) _exit(1);
        execv(command[0], command);
        _exit(1);
    }
    int result = 1;
    for (;;) {
        int status;
        pid_t child = waitpid(-1, &status, WNOHANG);
        if (child > 0) {
            if (child == group) {
                result = WIFEXITED(status) ? WEXITSTATUS(status) : 1;
                group = 0;
            }
            continue;
        }
        if (child < 0) { if (errno == EINTR) continue; return errno == ECHILD ? result : 1; }
        int sig = sigwaitinfo(&watched, NULL);
        if (sig < 0) { if (errno == EINTR) continue; return 1; }
        if (sig != SIGCHLD && group > 0) kill(group, SIGTERM);
    }
}

int main(int argc, char **argv) {
    if (argc >= 3 && !strcmp(argv[1], "--supervise")) return supervise(argv + 2);
    if (argc < 3) {
        fputs("usage: tls-signer PRIVATE_KEY.pem LEAF.der [APPLICATION ARG ...]\n", stderr);
        return 2;
    }
    if (argc == 3) return serve(argv[1], argv[2]);
    int requests[2], replies[2];
    if (private_pipe(requests) || private_pipe(replies)) return 1;
    pid_t parent = getpid(), child = fork();
    if (child < 0) return 1;
    if (child == 0) {
        if (prctl(PR_SET_PDEATHSIG, SIGKILL) || getppid() != parent ||
            dup2(requests[0], STDIN_FILENO) < 0 || dup2(replies[1], STDOUT_FILENO) < 0) _exit(1);
        close(requests[0]); close(requests[1]); close(replies[0]); close(replies[1]);
        _exit(serve(argv[1], argv[2]));
    }
    // Duplicate to temporaries first; never overwrite the other pipe end.
    int write_fd = fcntl(requests[1], F_DUPFD_CLOEXEC, 10);
    int read_fd = fcntl(replies[0], F_DUPFD_CLOEXEC, 10);
    close(requests[0]); close(requests[1]); close(replies[0]); close(replies[1]);
    if (write_fd >= 0 && read_fd >= 0 && dup2(write_fd, 3) >= 0 && dup2(read_fd, 4) >= 0 &&
        signal(SIGPIPE, SIG_IGN) != SIG_ERR && signal(SIGCHLD, SIG_IGN) != SIG_ERR) {
        execv(argv[3], argv + 3);
    }
    kill(child, SIGTERM);
    waitpid(child, NULL, 0);
    return 1;
}
