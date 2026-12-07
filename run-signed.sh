#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Muhammad H. Ali
# SPDX-License-Identifier: MIT
set -euo pipefail
[[ $# == 7 || $# == 8 ]] || { echo "usage: bash run-signed.sh SIGNER KEY.pem SERVICE LEAF.der PORT DNS ALPN [INTERMEDIATES.der]" >&2; exit 2; }
exec "$1" "$2" "$4" "$3" "$4" "$5" "$6" "$7" "${@:8}"
