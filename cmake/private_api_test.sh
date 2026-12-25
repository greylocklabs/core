#!/bin/sh
# private_api_test.sh <nm> <binary>
#
# Fails, naming them, while the binary uses symbols of Qt's private API.
set -eu
used="$("$1" -D --undefined-only "$2" | grep PRIVATE_API || true)"
if [ -n "$used" ]; then
    echo "$2 uses Qt's private API, which ties it to one Qt version:" >&2
    echo "$used" >&2
    exit 1
fi
