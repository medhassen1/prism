#!/usr/bin/env bash
# Render every bundled scene into an output directory (default: build/gallery).
# Usage: scripts/render_all.sh [OUT_DIR] [extra prism options...]
set -euo pipefail
cd "$(dirname "$0")/.."
out="${1:-build/gallery}"
shift || true
mkdir -p "$out"
for scene in scenes/*.scene; do
    name="$(basename "$scene" .scene)"
    echo "== $name"
    ./build/prism "$scene" -o "$out/$name.png" -q "$@"
done
echo "wrote $(ls "$out"/*.png | wc -l) images to $out"
