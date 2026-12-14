#!/bin/sh
set -eu

SRC_DIR=$(pwd)
BUILD_DIR="$SRC_DIR/build"

[ -f "$BUILD_DIR/CMakeCache.txt" ] || cmake -S "$SRC_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE="${BUILD_TYPE:-Debug}"
cmake --build "$BUILD_DIR" -j"$(nproc)"

exec "$BUILD_DIR/backend"
