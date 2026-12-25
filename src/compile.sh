#!/bin/bash -l
# Configure and build on the cluster.
set -eo pipefail

cd "$(dirname "${BASH_SOURCE[0]}")"
module purge
module load cuda/12.9 gcc/13.5

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
