#!/usr/bin/env bash
set -euo pipefail

usage() {
    echo "Usage: $0 [--destdir DIR] [--prefix PREFIX] [--manifest FILE]"
    echo ""
    echo "Options:"
    echo "  --destdir DIR    Root directory for staged install (DESTDIR)"
    echo "  --prefix PREFIX  Install prefix (default: /usr/local)"
    echo "  --manifest FILE  Path to flameshot_install_manifest.txt"
    echo "  -h, --help       Show this help"
    echo ""
    echo "Examples:"
    echo "  # Verify standard system install"
    echo "  $0 --prefix /usr"
    echo ""
    echo "  # Verify staged install with DESTDIR"
    echo "  $0 --destdir /tmp/install --prefix /usr"
    exit 1
}

DESTDIR=""
PREFIX="/usr/local"
MANIFEST=""

while [[ $# -gt 0 ]]; do
    case "$1" in
        --destdir)
            DESTDIR="${2:-}"
            shift 2
            ;;
        --prefix)
            PREFIX="${2:-}"
            shift 2
            ;;
        --manifest)
            MANIFEST="${2:-}"
            shift 2
            ;;
        -h|--help)
            usage
            ;;
        *)
            if [ -z "$PREFIX" ]; then
                PREFIX="$1"
            else
                echo "Unknown argument: $1" >&2
                usage
            fi
            shift
            ;;
    esac
done

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"

if [ -z "$MANIFEST" ]; then
    MANIFEST="${SCRIPT_DIR}/../build/flameshot_install_manifest.txt"
fi

if [ ! -f "$MANIFEST" ]; then
    echo "ERROR: install manifest not found at $MANIFEST" >&2
    echo "Use --manifest FILE to specify its location." >&2
    exit 1
fi

echo "Using manifest: $MANIFEST"

MISSING=0
CHECKED=0
GLOB_MISSING=0
SECTION=""

echo "Checking installed files..."
echo ""

while IFS= read -r line; do
    case "$line" in
        '#'*|'')
            continue
            ;;
        '['*']')
            SECTION="$line"
            continue
            ;;
    esac

    if [[ "$line" == "/"* ]]; then
        line="${line#/}"
    fi

    if [[ "$line" == *'*'* ]]; then
        full="${DESTDIR}${PREFIX}/${line}"
        dir_part="$(dirname "$full")"
        glob_base="$(basename "$full")"
        if [ -d "$dir_part" ]; then
            count=$(find "$dir_part" -maxdepth 1 -name "$glob_base" 2>/dev/null | wc -l | tr -d ' ')
            if [ "$count" -eq 0 ]; then
                echo "MISSING (glob): ${line}"
                GLOB_MISSING=$((GLOB_MISSING + 1))
            else
                CHECKED=$((CHECKED + count))
            fi
        else
            echo "MISSING (dir):  ${line}"
            GLOB_MISSING=$((GLOB_MISSING + 1))
        fi
    else
        full="${DESTDIR}${PREFIX}/${line}"
        if [ -e "$full" ]; then
            CHECKED=$((CHECKED + 1))
        else
            echo "MISSING:        ${line}"
            MISSING=$((MISSING + 1))
        fi
    fi
done < "$MANIFEST"

echo ""
echo "========================================="
echo " Install verification summary"
echo "========================================="
echo " Manifest:     $(basename "$MANIFEST")"
if [ -n "$DESTDIR" ]; then
    echo " DESTDIR:      $DESTDIR"
fi
echo " Prefix:       $PREFIX"
echo " Files OK:     $CHECKED"
echo " Files missing: $MISSING"
echo " Glob missing:  $GLOB_MISSING"
echo "========================================="

if [ "$MISSING" -gt 0 ] || [ "$GLOB_MISSING" -gt 0 ]; then
    echo "RESULT: FAIL - some installed files are missing"
    exit 1
else
    echo "RESULT: PASS - all manifest entries verified"
    exit 0
fi
