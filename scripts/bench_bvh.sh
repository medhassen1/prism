#!/usr/bin/env bash
# Compare render time with and without acceleration structures.
# Usage: scripts/bench_bvh.sh [scene ...]
# Defaults to the mesh-heavy bundled scenes. Brute force is slow on big scenes,
# so the image is kept tiny (80 pixels wide, one sample).
set -euo pipefail
cd "$(dirname "$0")/.."
bin=build/prism
[ -x "$bin" ] || { echo "build first: make" >&2; exit 1; }

scenes=("$@")
[ ${#scenes[@]} -gt 0 ] || scenes=(scenes/meshes.scene scenes/models.scene scenes/bvh_stress.scene)

now() { date +%s.%N; }

printf '%-24s %10s %12s %9s\n' scene "bvh (s)" "brute (s)" speedup
for scene in "${scenes[@]}"; do
    t0=$(now)
    "$bin" "$scene" -w 80 -s 1 -d 4 -q -o build/bench_bvh.ppm >/dev/null
    t1=$(now)
    "$bin" "$scene" -w 80 -s 1 -d 4 -q --no-bvh -o build/bench_brute.ppm >/dev/null
    t2=$(now)
    if ! cmp -s build/bench_bvh.ppm build/bench_brute.ppm; then
        echo "warning: $scene renders differently without the BVH" >&2
    fi
    awk -v n="$(basename "$scene" .scene)" -v a="$t0" -v b="$t1" -v c="$t2" \
        'BEGIN { fast = b - a; slow = c - b; printf "%-24s %10.3f %12.3f %8.1fx\n", n, fast, slow, slow / fast }'
done
