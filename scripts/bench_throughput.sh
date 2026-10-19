#!/usr/bin/env bash
# Measure path throughput for each bundled scene.
# Usage: scripts/bench_throughput.sh [-w WIDTH] [-s SAMPLES] [-j THREADS] [scene ...]
# "Paths" are camera paths (one per pixel sample); each path may bounce many
# times, so the figure is a throughput for this renderer, not a ray count.
set -euo pipefail
cd "$(dirname "$0")/.."
bin=build/prism
[ -x "$bin" ] || { echo "build first: make" >&2; exit 1; }

width=240 spp=16 threads=1
while getopts "w:s:j:" opt; do
    case $opt in
        w) width=$OPTARG ;;
        s) spp=$OPTARG ;;
        j) threads=$OPTARG ;;
        *) exit 2 ;;
    esac
done
shift $((OPTIND - 1))

scenes=("$@")
[ ${#scenes[@]} -gt 0 ] || scenes=(scenes/*.scene)

printf '%-14s %9s %9s %12s\n' scene "pixels" "time (s)" "Mpaths/s"
for scene in "${scenes[@]}"; do
    out=$("$bin" "$scene" -w "$width" -s "$spp" -j "$threads" -o build/bench_tp.ppm 2>/dev/null)
    line=$(printf '%s\n' "$out" | grep '^wrote ' | tail -1)
    # wrote FILE (WxH, N spp, Ts)
    parsed=$(printf '%s\n' "$line" | sed -E 's/.*\(([0-9]+)x([0-9]+), ([0-9]+) spp, ([0-9.e+-]+)s\).*/\1 \2 \3 \4/')
    awk -v name="$(basename "$scene" .scene)" -v p="$parsed" 'BEGIN {
        split(p, f, " ")
        px = f[1] * f[2]; spp = f[3]; t = f[4]
        printf "%-14s %9d %9.3f %12.3f\n", name, px, t, px * spp / t / 1e6 }'
done
