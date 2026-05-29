#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

QT6_DIR="${QT6_DIR:-}"
BUILD_TYPE="${BUILD_TYPE:-Release}"
EXTRA_CMAKE_ARGS="${EXTRA_CMAKE_ARGS:-}"

PLATFORMS=("Linux" "Darwin" "Windows")
RESULTS=()

for PLATFORM in "${PLATFORMS[@]}"; do
    BUILD_DIR="${PROJECT_ROOT}/build_verify_${PLATFORM}"
    INSTALL_DIR="/tmp/flameshot-verify-${PLATFORM}"
    PREFIX="/usr/local"
    if [ "$PLATFORM" = "Linux" ]; then
        PREFIX="/usr"
    fi

    echo "=============================================="
    echo " Verifying platform: ${PLATFORM}"
    echo "=============================================="

    rm -rf "${BUILD_DIR}" "${INSTALL_DIR}"

    CMAKE_ARGS=(
        -S "${PROJECT_ROOT}"
        -B "${BUILD_DIR}"
        -DCMAKE_BUILD_TYPE="${BUILD_TYPE}"
        -DCMAKE_INSTALL_PREFIX="${PREFIX}"
        -DFLAMESHOT_SIMULATE_PLATFORM="${PLATFORM}"
        -DUSE_MONOCHROME_ICON=True
    )

    if [ -n "${QT6_DIR}" ]; then
        CMAKE_ARGS+=(-DQt6_DIR="${QT6_DIR}")
    fi

    if [ -n "${EXTRA_CMAKE_ARGS}" ]; then
        CMAKE_ARGS+=(${EXTRA_CMAKE_ARGS})
    fi

    echo "  Configuring..."
    cmake "${CMAKE_ARGS}" 2>&1 | tail -3

    echo "  Building..."
    cmake --build "${BUILD_DIR}" -j"$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)" 2>&1 | tail -2

    echo "  Installing to ${INSTALL_DIR}..."
    DESTDIR="${INSTALL_DIR}" cmake --install "${BUILD_DIR}" 2>&1 | tail -3

    MANIFEST="${BUILD_DIR}/flameshot_install_manifest.txt"
    if [ ! -f "$MANIFEST" ]; then
        echo "  FAIL: manifest not generated"
        RESULTS+=("FAIL (${PLATFORM}: no manifest)")
        continue
    fi

    echo ""
    echo "  Manifest content:"
    cat "$MANIFEST"
    echo ""

    echo "  Installed files (top level):"
    find "${INSTALL_DIR}" -maxdepth 4 -type f | head -30
    echo ""

    echo "  Running verify_install..."
    VERIFY_ARGS=(
        --destdir "${INSTALL_DIR}"
        --prefix "${PREFIX}"
        --manifest "${MANIFEST}"
    )

    if "${SCRIPT_DIR}/verify_install.sh" "${VERIFY_ARGS[@]}"; then
        RESULTS+=("PASS (${PLATFORM})")
    else
        RESULTS+=("FAIL (${PLATFORM})")
    fi

    echo ""
done

echo "=============================================="
echo " Cross-platform verification summary"
echo "=============================================="
for R in "${RESULTS[@]}"; do
    echo "  ${R}"
done
echo "=============================================="

for R in "${RESULTS[@]}"; do
    if [[ "$R" == FAIL* ]]; then
        exit 1
    fi
done
exit 0
