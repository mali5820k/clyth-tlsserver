#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Muhammad H. Ali
# SPDX-License-Identifier: MIT
set -euo pipefail
[[ $# == 4 ]] || { echo "usage: bash build-signer.sh CLYTHC CHECKOUT TLS_BUILD_CACHE OUT" >&2; exit 2; }
src=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
compiler=$(realpath -- "$1")
sdk=$(dirname -- "$(dirname -- "$compiler")")
root=$(realpath -- "$2"); tls=$(realpath -m -- "$3"); out=$(realpath -m -- "$4")
mkdir -p "$out"
CLYTHC="$compiler" "$root/ecosystem/clythp/build-tls-provider.sh" "$tls"
export ZIG_LOCAL_CACHE_DIR="$out/.build/zig-local" ZIG_GLOBAL_CACHE_DIR="$out/.build/zig-global"
"$sdk/libexec/zig-c.sh" -std=c11 -Wall -Wextra -Werror -g0 -Wl,--strip-debug -I"$tls/prefix/include" \
    "$src/linux/signer.c" "$tls/prefix/lib/libcrypto.a" "$sdk/lib/allocator.o" -ldl -pthread -o "$out/tls-signer"
"$sdk/libexec/audit_no_gnu_abi.sh" "$out/tls-signer"
python3 -B "$root/ecosystem/clythp/native/notices.py" "$out/notices"
notices=("$out/notices/openssl.json")
if [[ -f "$src/sources.txt.licenses.json" ]]; then notices+=("$src/sources.txt.licenses.json"); fi
python3 -B "$sdk/libexec/notices.py" "$sdk/ExternalLicenses.json" "$out/tls-signer.licenses.json" "${notices[@]}"
