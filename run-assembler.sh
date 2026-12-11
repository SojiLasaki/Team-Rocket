#!/bin/sh
set -eu

project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
input_path=${1:-}
if [ -z "$input_path" ]; then
    printf 'Path to the .txt assembly source: '
    IFS= read -r input_path
fi

case "$input_path" in
    /*) ;;
    *) input_path="$(pwd -P)/$input_path" ;;
esac

input_dir=$(dirname -- "$input_path")
input_file=$(basename -- "$input_path")
if [ ! -f "$input_path" ]; then
    printf 'Input file not found: %s\n' "$input_path" >&2
    exit 2
fi
case "$input_file" in
    *.txt|*.TXT) ;;
    *) printf 'Input must be a .txt file: %s\n' "$input_file" >&2; exit 2 ;;
esac

export INPUT_DIR="$input_dir"
export INPUT_FILE="$input_file"
export HOST_UID="$(id -u)"
export HOST_GID="$(id -g)"

exec docker compose --project-directory "$project_dir" \
    -f "$project_dir/compose.yaml" run --build --rm assembler
