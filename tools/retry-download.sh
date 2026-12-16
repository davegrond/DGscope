#!/usr/bin/env bash
# Retry resolution failures only. Preserve the final command exit code.
set -euo pipefail
log=$(mktemp)
trap 'rm -f "$log"' EXIT
for delay in 10 30 0; do
    if "$@" 2>&1 | tee "$log"; then
        exit 0
    else
        status=$?
    fi
    if (( delay == 0 )) || ! grep -Eiq 'could not resolve plugin artifact|could not (GET|HEAD|download) |failed to download|failed to fetch URL|UnknownHostException|SocketTimeoutException|connection (reset|timed out)|read timed out|temporary failure in name resolution|HTTP[^ ]* (429|50[0234])' "$log"; then
        exit "$status"
    fi
    echo "Dependency download failed. Retrying in $delay seconds." >&2
    sleep "$delay"
done
