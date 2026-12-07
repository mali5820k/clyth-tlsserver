#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Muhammad H. Ali
# SPDX-License-Identifier: MIT
set -euo pipefail
if [[ ${1:-} == --child ]]; then
    shift
    # The HTTP worker supervisor appends its zero-based ordinal. Preserve the
    # optional issuer-chain argument after the endpoint's protocol argument.
    args=("$4" "$5" "$6" "$7@${!#}")
    if [[ $# == 9 ]]; then args+=("$8"); fi
    exec "$1" "$2" "$4" "$3" "${args[@]}"
fi
[[ $# == 9 || $# == 10 ]] || {
    echo "usage: bash run-workers.sh HTTP_WORKERS COUNT SIGNER KEY.pem SERVICE LEAF.der PORT DNS ALPN [ISSUERS.der]" >&2
    exit 2
}
exec "$3" --supervise "$1" "$2" /bin/bash "$0" --child "${@:3}"
