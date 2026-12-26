#!/usr/bin/env bash
# Sync src/ to the Lichtenberg cluster. Run on the Mac.
set -euo pipefail

SRC="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/src"
REMOTE="lcluster"
DEST="/home/kurse/kurs00108/<username>/pmpp_final_project/"

# No --delete, so logs and outputs on the cluster are never removed.
rsync -avz \
    --exclude='build' \
    --exclude='out' \
    --exclude='.*' \
    "${SRC}/" "${REMOTE}:${DEST}"
