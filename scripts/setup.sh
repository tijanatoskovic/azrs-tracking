#!/bin/sh

set -e

cp scripts/hooks/* .git/hooks

BUILD_DIR=${BUILD_DIR:-"build"}

mkdir -p "$BUILD_DIR"

conan install . --output-folder="$BUILD_DIR" --build=missing

cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Debug -DCMAKE_TOOLCHAIN_FILE="conan_toolchain.cmake"