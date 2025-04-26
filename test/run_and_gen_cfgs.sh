#!/bin/bash

# Usage:
#   ./generate_cfg.sh <program_basename> --input "your input here"
#   ./generate_cfg.sh <program_basename> --file input.txt

set -e

PROGRAM="$1"
MODE="$2"
VALUE="$3"

if [[ -z "$PROGRAM" || -z "$MODE" || -z "$VALUE" ]]; then
    echo "Usage:"
    echo "  $0 <program_basename> --input \"your input here\""
    echo "  $0 <program_basename> --file input.txt"
    exit 1
fi

if [[ "$MODE" == "--input" ]]; then
    INPUT_CMD="echo \"$VALUE\""
elif [[ "$MODE" == "--file" ]]; then
    if [[ ! -f "$VALUE" ]]; then
        echo "Error: File '$VALUE' not found."
        exit 1
    fi
    INPUT_CMD="cat \"$VALUE\""
else
    echo "Error: Invalid mode '$MODE'. Use --input or --file."
    exit 1
fi

# clear all previous jsonl files since our code just appends to them
rm -f *.jsonl

# Run the program with specified input
echo "Running program with provided input..."
eval "$INPUT_CMD" | ./"$PROGRAM" > /dev/null || echo "Error: Program exited."


# Generate colored CFGs
echo "Generating colored CFGs for each function..."
for f in "$PROGRAM".*.cfg.dot; do
    jsonl="$PROGRAM.prof.jsonl"
    base="${f%.cfg.dot}"
    time_colored="${base}.colored_cfg_time.dot"
    mem_colored="${base}.colored_cfg_mem.dot"
    time_png="${base}.colored_cfg_time.png"
    mem_png="${base}.colored_cfg_mem.png"

    if [[ -f "$jsonl" && -f "$f" ]]; then
        python3 ../src/color_cfg_time.py "$jsonl" "$f" "$time_colored"
        python3 ../src/color_cfg_memory.py "$jsonl" "$f" "$mem_colored"
        # Uncomment to generate PNGs for each function
        # dot -Tpng "$colored" -o "$png"
    else
        echo "Warning: missing profiling JSONL or CFG dot for $f"
    fi
done

# Merge all CFGs into one
echo "Merging colored CFGs..."
python3 ../src/merge_dot_files.py "$PROGRAM" time
python3 ../src/merge_dot_files.py "$PROGRAM" memory
dot -Tpng "$PROGRAM.colored_cfg_time.dot" -o "$PROGRAM.colored_cfg_time.png"
dot -Tpng "$PROGRAM.colored_cfg_mem.dot" -o "$PROGRAM.colored_cfg_mem.png"
echo "Done!"