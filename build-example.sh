#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Muhammad H. Ali
# SPDX-License-Identifier: MIT
set -euo pipefail
[[ $# == 4 ]] || { echo "usage: bash build-example.sh CLYTHC TLS_MODULE_DIR WEB_MODULE_DIR OUT" >&2; exit 2; }
src=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
cli=$(realpath -- "$1")
tls=$(realpath -- "$2")
web=$(realpath -- "$3")
mkdir -p -- "$4"
cd -- "$4"
bindings=()
for dep in sha256 tlskeys tlsrecords x25519 x509 tlsclient; do bindings+=(--module "$dep=$tls/$dep.cmod"); done
"$cli" build-module "$src" --name tlsserver "${bindings[@]}" -o tlsserver.cmod
"$cli" build "$src/examples/https.clyth" "${bindings[@]}" --module h2wire="$web/h2wire.cmod" --module web="$web/web.cmod" --module tlsserver=tlsserver.cmod -o https-service
