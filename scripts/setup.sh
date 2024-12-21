#!/bin/sh

set -e

cp scripts/hooks/* .git/hooks

BUILD_DIR=${BUILD_DIR:-"build"}
mkdir -p "$BUILD_DIR"

conan install . --output-folder="$BUILD_DIR" --build=missing

cmake -G Ninja --preset conan-release
