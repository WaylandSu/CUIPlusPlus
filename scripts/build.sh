#!/usr/bin/env sh
# Configure, build and smoke-test CUI++ on Linux, macOS or a POSIX shell.
set -eu

usage() {
    cat <<'EOF'
Usage: scripts/build.sh [options]

Options:
  --cui PATH        Path to the CUI source tree (default: $CUI_SOURCE_DIR,
                    then ../CUI, then ../CUI-master)
  --build-dir DIR   Build directory (default: <repo>/build)
  --config NAME     CMake configuration (default: Release)
  --clean           Delete the build directory before configuring
  --no-examples     Do not build the example programs
  --no-tests        Do not build or run the smoke test
  -h, --help        Show this help

Examples:
  ./scripts/build.sh
  ./scripts/build.sh --cui ../CUI --clean
  ./scripts/build.sh --build-dir build-debug --config Debug
EOF
}

CUI_SOURCE="${CUI_SOURCE_DIR:-}"
BUILD_DIR=""
CONFIG="Release"
CLEAN=0
BUILD_EXAMPLES=1
BUILD_TESTS=1

while [ $# -gt 0 ]; do
    case "$1" in
        --cui)
            [ $# -ge 2 ] || { echo "error: --cui needs a path" >&2; exit 2; }
            CUI_SOURCE="$2"
            shift 2
            ;;
        --build-dir)
            [ $# -ge 2 ] || { echo "error: --build-dir needs a path" >&2; exit 2; }
            BUILD_DIR="$2"
            shift 2
            ;;
        --config)
            [ $# -ge 2 ] || { echo "error: --config needs a value" >&2; exit 2; }
            CONFIG="$2"
            shift 2
            ;;
        --clean)
            CLEAN=1
            shift
            ;;
        --no-examples)
            BUILD_EXAMPLES=0
            shift
            ;;
        --no-tests)
            BUILD_TESTS=0
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "error: unknown option: $1" >&2
            usage >&2
            exit 2
            ;;
    esac
done

if ! command -v cmake >/dev/null 2>&1; then
    echo "error: CMake 3.14 or newer was not found on PATH." >&2
    exit 1
fi

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
PARENT=$(dirname -- "$ROOT")

find_cui() {
    for candidate in "$@"; do
        [ -n "$candidate" ] || continue
        if [ -f "$candidate/CMakeLists.txt" ]; then
            (CDPATH= cd -- "$candidate" && pwd)
            return 0
        fi
    done
    return 1
}

if ! CUI_DIR=$(find_cui "$CUI_SOURCE" "$PARENT/CUI" "$PARENT/CUI-master"); then
    cat >&2 <<'EOF'
error: CUI source tree not found.

Clone CUI next to this repository:
  git clone --branch v1.4.0 --depth 1 https://github.com/yappologistic/CUI.git ../CUI

Or pass the path explicitly:
  ./scripts/build.sh --cui /path/to/CUI
EOF
    exit 1
fi

[ -n "$BUILD_DIR" ] || BUILD_DIR="$ROOT/build"

if [ "$CLEAN" -eq 1 ]; then
    rm -rf -- "$BUILD_DIR"
fi

echo "CUI source: $CUI_DIR"
echo "Configuring CUI++ ($CONFIG)..."
set -- -S "$ROOT" -B "$BUILD_DIR" \
    "-DCMAKE_BUILD_TYPE=$CONFIG" \
    "-DCUI_SOURCE_DIR=$CUI_DIR"
[ "$BUILD_EXAMPLES" -eq 1 ] || set -- "$@" -DCUIXX_BUILD_EXAMPLES=OFF
[ "$BUILD_TESTS" -eq 1 ] || set -- "$@" -DCUIXX_BUILD_TESTS=OFF
cmake "$@"

echo "Building..."
cmake --build "$BUILD_DIR" --config "$CONFIG" --parallel

if [ "$BUILD_TESTS" -eq 1 ]; then
    SMOKE=""
    for candidate in \
        "$BUILD_DIR/cuixx_smoke" \
        "$BUILD_DIR/cuixx_smoke.exe" \
        "$BUILD_DIR/$CONFIG/cuixx_smoke" \
        "$BUILD_DIR/$CONFIG/cuixx_smoke.exe"
    do
        if [ -f "$candidate" ]; then
            SMOKE="$candidate"
            break
        fi
    done
    if [ -z "$SMOKE" ]; then
        echo "error: build succeeded, but the cuixx_smoke executable was not found." >&2
        exit 1
    fi
    echo "Running smoke test: $SMOKE"
    "$SMOKE"
fi

printf '\nBuild complete: %s\n' "$BUILD_DIR"
echo "Executables are in that directory; multi-config generators add a '$CONFIG' subfolder."
