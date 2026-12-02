#!/bin/bash

set -e

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

make

shopt -s nullglob
scene_files=(inputs/*.json)

if ((${#scene_files[@]} == 0)); then
    echo "No scene files found in $SCRIPT_DIR/inputs" >&2
    exit 1
fi

total_time=0

for file in "${scene_files[@]}"; do
    start_time=$(date +%s%N)
    ./raytracer "$file" > /dev/null 2>&1
    end_time=$(date +%s%N)
    elapsed=$(awk -v start="$start_time" -v end="$end_time" \
        'BEGIN { printf "%.3f", (end - start) / 1000000000 }')
    printf "%s : %s seconds\n" "$(basename "$file")" "$elapsed"
    total_time=$(awk -v total="$total_time" -v elapsed="$elapsed" \
        'BEGIN { printf "%.3f", total + elapsed }')
done

printf "Total : %s seconds\n" "$total_time"

