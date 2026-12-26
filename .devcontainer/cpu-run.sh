#!/usr/bin/env bash
# Builds the project with cuda4cpu and runs it on the CPU. The sources are not changed.
# Usage: bash .devcontainer/cpu-run.sh [sheets|spherecube] [n]    (default: sheets 8)
#
# For checking results only: timings mean nothing, and a run that works here
# must still be confirmed on a GPU on Lichtenberg.
set -euo pipefail

project_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="${CPU_BUILD_DIR:-/tmp/pmpp-cpu}"

rm -rf "$build_dir/source"
mkdir -p "$build_dir/source" "$build_dir/out"
cp -R "$project_dir"/src/*.cu "$project_dir"/src/*.cpp "$project_dir"/src/include "$build_dir/source/"

# cuda4cpu cannot parse a kernel launch hidden in the CALL macro, so the copy
# gets the launch written out. The #define becomes an empty line, which keeps
# the line numbers of error messages equal to those of the real file.
sed -i -E \
    -e 's/^#define CALL\(.*$//' \
    -e 's/CALL\(([A-Za-z_][A-Za-z0-9_:]*(<[^()]*>)?)\)/\1<<<gb.first, gb.second>>>/g' \
    "$build_dir"/source/*.cu

cuda4cpu-nvcc -O2 -g -std=c++20 --extended-lambda --expt-relaxed-constexpr \
    -I"$build_dir/source/include" -I/usr/local/cuda/include/cccl \
    "$build_dir"/source/*.cpp "$build_dir"/source/*.cu -o "$build_dir/pmpp_final_cpu"

cd "$build_dir/out"
"$build_dir/pmpp_final_cpu" "${1:-sheets}" "${2:-8}"
echo "files written to $build_dir/out"
