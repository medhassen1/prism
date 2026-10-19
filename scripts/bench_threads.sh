#!/usr/bin/env bash
# Measure how render time scales with worker threads, and check that the
# image is identical regardless of thread count.
# Usage: scripts/bench_threads.sh [-w WIDTH] [-s SAMPLES] [scene] [thread counts...]
set -euo pipefail
cd "$(dirname "$0")/.."
bin=build/prism
[ -x "$bin" ] || { echo "build first: make" >&2; exit 1; }

width=320 spp=48
while getopts "w:s:" opt; do
    case $opt in
        w) width=$OPTARG ;;
        s) spp=$OPTARG ;;
        *) exit 2 ;;
    esac
done
shift $((OPTIND - 1))

scene=${1:-scenes/cornell.scene}
[ $# -gt 0 ] && shift
counts=("$@")
[ ${#counts[@]} -gt 0 ] || counts=(1 2 4 8)

printf 'scene %s, %s px wide, %s spp, %s logical cpus\n' "$scene" "$width" "$spp" "$(nproc)"
printf '%8s %10s %9s %11s %s\n' threads "time (s)" speedup efficiency image
base=""
ref=""
for j in "${counts[@]}"; do
    out=$("$bin" "$scene" -w "$width" -s "$spp" -j "$j" -o "build/bench_threads_$j.ppm" 2>/dev/null)
    t=$(printf '%s\n' "$out" | sed -nE 's/^wrote .*, ([0-9.e+-]+)s\)$/\1/p' | tail -1)
    [ -n "$base" ] || base=$t
    if [ -z "$ref" ]; then ref="build/bench_threads_$j.ppm"; same="reference"
    elif cmp -s "$ref" "build/bench_threads_$j.ppm"; then same="identical"
    else same="DIFFERENT"; fi
    awk -v j="$j" -v t="$t" -v b="$base" -v s="$same" \
        'BEGIN { printf "%8d %10.3f %8.2fx %10.0f%% %s\n", j, t, b / t, 100 * b / t / j, s }'
done
