#!/bin/sh
DIR="$(cd "$(dirname "$0")" && pwd)"
[ -x "$DIR/client" ] || chmod +x "$DIR/client"
LD_LIBRARY_PATH="$DIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" exec "$DIR/client" "$@"
