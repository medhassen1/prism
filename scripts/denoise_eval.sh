#!/usr/bin/env bash
# Print a Markdown table of PSNR before and after denoising for a few scenes and sample counts.
# Usage: scripts/denoise_eval.sh [BUILD_DIR] [WIDTH]
# Each scene is first rendered at high sample count to act as the converged reference.
set -euo pipefail
BUILD="${1:-build}"
WIDTH="${2:-160}"
REF_SPP="${REF_SPP:-1500}"
SCENES="${SCENES:-cornell spheres lighting textures}"
SPPS="${SPPS:-4 8 16 32}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

echo "| scene | spp | noisy PSNR (dB) | denoised PSNR (dB) | gain (dB) |"
echo "| ----- | --- | --------------- | ------------------ | --------- |"
for scene in $SCENES; do
  "$BUILD/prism" "scenes/$scene.scene" -o "$TMP/ref.ppm" -w "$WIDTH" -s "$REF_SPP" -j 0 -q --seed 777 --tonemap reinhard
  for spp in $SPPS; do
    line="$("$BUILD/prism" "scenes/$scene.scene" -o "$TMP/out.ppm" -w "$WIDTH" -s "$spp" -j 0 -q --seed 5 \
      --tonemap reinhard --denoise --reference "$TMP/ref.ppm" | grep 'psnr vs reference')"
    raw="$(echo "$line" | sed -E 's/.*reference: ([0-9.]+) dB raw.*/\1/')"
    den="$(echo "$line" | sed -E 's/.*raw, ([0-9.]+) dB denoised.*/\1/')"
    gain="$(awk -v a="$raw" -v b="$den" 'BEGIN { printf "%.1f", b - a }')"
    printf '| %s | %s | %.1f | %.1f | %s |\n' "$scene" "$spp" "$raw" "$den" "$gain"
  done
done
