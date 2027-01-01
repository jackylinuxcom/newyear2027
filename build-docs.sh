#!/bin/sh
# Copy a finished build into docs/. Usage: build-docs.sh <deploy/images/unkernel-wasm32>
set -e
cd "$(dirname "$0")/docs"
install -m 0644 "$1"/unkernel-web/*.mjs "$1/unkernel-web/unkernel.wasm" unkernel/
install -m 0644 "$1/unkernel-web/coi-serviceworker.min.js" .
install -m 0644 "$1/newyear-image-unkernel-wasm32.rootfs.cpio.gz" rootfs.cpio.gz
