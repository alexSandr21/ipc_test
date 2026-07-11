#!/bin/bash

set -e

BUILD_TYPE="Debug"
BUILD_DIR="build-debug"

case "${1:-debug}" in
    debug)
        BUILD_TYPE="Debug"
        BUILD_DIR="build-debug"
        ;;
    release)
        BUILD_TYPE="Release"
        BUILD_DIR="build-release"
        ;;
    *)
        echo "Usage: $0 [debug|release]"
        exit 1
        ;;
esac

echo "Building ${BUILD_TYPE}..."

cmake -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE="${BUILD_TYPE}"
cmake --build "${BUILD_DIR}"

echo
echo "Done."
echo "Executable: ${BUILD_DIR}/IPCTest"
