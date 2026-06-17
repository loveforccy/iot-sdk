#!/bin/bash

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
INSTALL_DIR="${SCRIPT_DIR}/install"

THIRDPARTY_DIR="${SCRIPT_DIR}/third_party/install"

TOOLCHAIN_FILE=""
BUILD_EXAMPLES=ON
USE_MBEDTLS=ON
USE_ZLIB=ON
CLEAN=0

print_usage() {
    echo "Usage: $0 [OPTIONS]"
    echo ""
    echo "Options:"
    echo "  -c, --clean               Clean build directory before building"
    echo "  -t, --toolchain <file>    Specify CMake toolchain file for cross-compilation"
    echo "  --thirdparty-dir <dir>    Specify third-party library install directory"
    echo "  --no-examples             Do not build example programs"
    echo "  --no-mbedtls              Disable mbedTLS support"
    echo "  --no-zlib                 Disable zlib support"
    echo "  -h, --help                Show this help message"
    echo ""
    echo "Examples:"
    echo "  $0                                              # Build with default settings"
    echo "  $0 -t cmake/toolchain-arm-linux.cmake           # Cross-compile for ARM"
    echo "  $0 --thirdparty-dir /path/to/libs               # Specify third-party directory"
    echo "  $0 --no-mbedtls --no-zlib                       # Build without mbedtls and zlib"
    echo "  $0 -c                                           # Clean and rebuild"
}

while [[ $# -gt 0 ]]; do
    case $1 in
        -c|--clean)
            CLEAN=1
            shift
            ;;
        -h|--help)
            print_usage
            exit 0
            ;;
        -t|--toolchain)
            if [[ -z "$2" || "$2" == -* ]]; then
                echo "Error: --toolchain requires a file argument"
                exit 1
            fi
            TOOLCHAIN_FILE="$2"
            shift 2
            ;;
        --thirdparty-dir)
            if [[ -z "$2" || "$2" == -* ]]; then
                echo "Error: --thirdparty-dir requires a directory argument"
                exit 1
            fi
            THIRDPARTY_DIR="$2"
            shift 2
            ;;
        --no-examples)
            BUILD_EXAMPLES=OFF
            shift
            ;;
        --no-mbedtls)
            USE_MBEDTLS=OFF
            shift
            ;;
        --no-zlib)
            USE_ZLIB=OFF
            shift
            ;;
        *)
            echo "Unknown option: $1"
            print_usage
            exit 1
            ;;
    esac
done

echo "=========================================="
echo "IoT SDK Build Configuration"
echo "=========================================="
echo "Build directory:     ${BUILD_DIR}"
echo "Install directory:   ${INSTALL_DIR}"
echo "Third-party dir:     ${THIRDPARTY_DIR}"
echo "Build examples:      ${BUILD_EXAMPLES}"
echo "Use mbedTLS:         ${USE_MBEDTLS}"
echo "Use zlib:            ${USE_ZLIB}"
if [ -n "$TOOLCHAIN_FILE" ]; then
    echo "Toolchain file:      ${TOOLCHAIN_FILE}"
fi
echo "=========================================="
echo ""

mkdir -p "${BUILD_DIR}"

if [ "$CLEAN" -eq 1 ]; then
    echo "Cleaning build directory..."
    rm -rf "${BUILD_DIR}"/*
fi

CMAKE_ARGS=(
    -DCMAKE_INSTALL_PREFIX="${INSTALL_DIR}"
    -DTHIRDPARTY_DIR="${THIRDPARTY_DIR}"
    -DBUILD_EXAMPLES="${BUILD_EXAMPLES}"
    -DUSE_MBEDTLS="${USE_MBEDTLS}"
    -DUSE_ZLIB="${USE_ZLIB}"
)

if [ -n "$TOOLCHAIN_FILE" ]; then
    CMAKE_ARGS+=(-DCMAKE_TOOLCHAIN_FILE="${TOOLCHAIN_FILE}")
fi

echo "Configuring IoT SDK..."
cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" "${CMAKE_ARGS[@]}"

echo "Building IoT SDK..."
cmake --build "${BUILD_DIR}" --config Release -j$(nproc)

echo "Installing IoT SDK..."
cmake --install "${BUILD_DIR}"

echo ""
echo "=========================================="
echo "Build completed!"
echo "IoT SDK installed to: ${INSTALL_DIR}"
echo "=========================================="