#!/bin/bash
# Regenerate the SARibbon 3.0 amalgamated products (never committed):
#   src/SARibbonCore.h/.cpp      core only
#   src/SARibbonWidgets.h/.cpp   core + widgets (the pair most applications use)
#
# The script can be started from any directory:
#   bash tools/Amalgamate.sh            # Git Bash / MSYS2 / WSL
#   powershell -File tools/Amalgamate.ps1   # native Windows PowerShell
#
# This file is intentionally ASCII-only (NOTES B4): ASCII bytes are identical in
# GBK and UTF-8, so no editor/agent can corrupt it by encoding.
#
# Amalgamate.exe is a Windows binary. On Linux/WSL it runs through Windows
# interop; on a native Linux host use a Windows machine (or Wine) instead.
set -e

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
REPO_ROOT=$(cd "$SCRIPT_DIR/.." && pwd)
DEST="$REPO_ROOT/src"
AMALG="$SCRIPT_DIR/Amalgamate.exe"
MIRROR="$SCRIPT_DIR/_amalg_include"

PAUSE=0
while [ $# -gt 0 ]; do
    case "$1" in
        -p | --pause) PAUSE=1 ;;
        -h | --help)
            cat <<'EOF'
Usage: tools/Amalgamate.sh [options]

  (no option)   regenerate src/SARibbonCore.* and src/SARibbonWidgets.*
  -p, --pause   wait for a key press before exiting
  -h, --help    show this help

The products are written next to the sources in src/ and are git-ignored.
EOF
            exit 0
            ;;
        *)
            echo "ERROR: unknown argument: $1" >&2
            exit 2
            ;;
    esac
    shift
done

if [ ! -f "$AMALG" ]; then
    echo "ERROR: missing $AMALG" >&2
    exit 1
fi

# The output path is passed to a Windows executable. Git Bash/MSYS2 uses
# cygpath, WSL uses wslpath; native Linux has neither (Amalgamate.exe only runs
# through Windows interop anyway). Convert the existing temp directory once:
# wslpath refuses paths whose final component does not exist yet.
winpath() {
    if command -v cygpath >/dev/null 2>&1; then
        cygpath -m "$1"
    elif command -v wslpath >/dev/null 2>&1; then
        wslpath -w "$1"
    else
        printf '%s' "$1"
    fi
}

# Amalgamate writes to a fresh temp file under src/, so a non-zero exit code
# always means a real failure (exit code 1 would otherwise also mean "output is
# identical").
TMP_DIR=$(mktemp -d "$DEST/.amalgamate.XXXXXX")
TMP_DIR_WIN=$(winpath "$TMP_DIR")
cleanup() {
    rm -rf "$TMP_DIR" "$MIRROR"
}
trap cleanup EXIT

# --- namespaced-include mirror (plan-01 S8, extended plan-03 S1) ---
# Forwarding headers in src/widgets and cross-includes inside src/core use
# <SARibbonCore/xxx.h>; that layout only exists in the build-tree sync dir /
# install tree, so mirror it here.
rm -rf "$MIRROR"
mkdir -p "$MIRROR/SARibbonCore"
find "$DEST/core" -type f \( -name '*.h' -o -name '*.hpp' \) -exec cp {} "$MIRROR/SARibbonCore/" \;
# SARibbonCoreConfig.h is generated into the build tree (plan-01 S4/S6.2).
# Pick it up if a configured build tree is present.
for cfg in "$REPO_ROOT"/build*/include/SARibbonCore/SARibbonCoreConfig.h; do
    if [ -f "$cfg" ]; then
        cp "$cfg" "$MIRROR/SARibbonCore/"
        break
    fi
done

# Amalgamate resolves the template's relative includes from the template dir;
# running from tools/ also keeps the "../qrc_*.cpp" includes working.
cd "$SCRIPT_DIR"

# Amalgamate.exe returns 1 when the output file is unchanged ("No need to write -
# new file is identical"). Because every run writes to a fresh temp file, a
# non-zero exit code always means a real failure.
run_amalg() {
    set +e
    "$@"
    local rc=$?
    set -e
    if [ "$rc" -ne 0 ]; then
        echo "ERROR: Amalgamate.exe failed with exit code $rc" >&2
        exit "$rc"
    fi
}

# --- SARibbonCore single file (core only) ---
# Both passes keep the mirror: core sources include each other via the quoted
# same-dir form (dedup path identical to the template path) and via the
# <SARibbonCore/X.h> flat form (dedup path identical to the mirror path), and
# no core header carries Q_OBJECT into the .cpp product.
OPTS_CORE='-i ../src/core -i _amalg_include -i _amalg_include/SARibbonCore -w *.cpp;*.h;*.hpp -s'

run_amalg ./Amalgamate.exe $OPTS_CORE \
    ./amalgamate/SARibbonCoreAmalgamTemplate.h "$TMP_DIR_WIN/SARibbonCore.h"
run_amalg ./Amalgamate.exe $OPTS_CORE \
    ./amalgamate/SARibbonCoreAmalgamTemplate.cpp "$TMP_DIR_WIN/SARibbonCore.cpp"

# --- SARibbonWidgets single file (core + widgets) ---
# The .h pass needs the mirror to resolve <SARibbonCore/...> forwarding includes.
# The .cpp pass deliberately omits it: the angle includes stay raw and are
# rewritten to "SARibbonWidgets.h" by the sed below (inlining through the mirror
# would duplicate Q_OBJECT headers into the .cpp product and break AUTOMOC;
# verified in plan-02 S2, NOTES B23).
OPTS_WIDGETS_H='-i ../src/widgets -i ../src/widgets/colorWidgets -i ../src/core -i _amalg_include -w *.cpp;*.h;*.hpp -s'
OPTS_WIDGETS_CPP='-i ../src/widgets -i ../src/widgets/colorWidgets -i ../src/core -w *.cpp;*.h;*.hpp -s'

run_amalg ./Amalgamate.exe $OPTS_WIDGETS_H \
    ./amalgamate/SARibbonWidgetsAmalgamTemplate.h "$TMP_DIR_WIN/SARibbonWidgets.h"
run_amalg ./Amalgamate.exe $OPTS_WIDGETS_CPP \
    ./amalgamate/SARibbonWidgetsAmalgamTemplate.cpp "$TMP_DIR_WIN/SARibbonWidgets.cpp"

# --- artifact sanity: all 4 non-empty files before replacing the old ones ---
for f in SARibbonCore.h SARibbonCore.cpp SARibbonWidgets.h SARibbonWidgets.cpp; do
    if [ ! -s "$TMP_DIR/$f" ]; then
        echo "ERROR: missing or empty artifact $TMP_DIR/$f" >&2
        exit 1
    fi
done

# --- post-processing ---
# Amalgamate.exe cannot resolve "../X.h" includes when the including file was
# reached through a ".." path, and cannot deduplicate angle <SARibbonCore/...>
# includes left raw by the cpp pass (both verified by experiment, NOTES B17/B23).
# The content of every core header is already inside the product headers, so:
# 1) strip the leftover "../SARibbonWidgetsGlobal.h" lines (guard-identical content)
# 2) point raw <SARibbonCore/X.h> / <SARibbonCore/X.hpp> lines at the product
#    headers. The extension must be matched with -E: the old BRE '\.h*' means
#    "a dot then zero or more h", so it silently skipped the .hpp members
#    (SARibbonQt5Compat.hpp), which only surfaced once a core .cpp started
#    including one through the angle form.
sed -i '/#include "\.\.\/SARibbonWidgetsGlobal.h"/d' \
    "$TMP_DIR/SARibbonCore.h" "$TMP_DIR/SARibbonCore.cpp" \
    "$TMP_DIR/SARibbonWidgets.h" "$TMP_DIR/SARibbonWidgets.cpp"
sed -i -E 's#include <SARibbonCore/[A-Za-z0-9_]+\.(h|hpp)>#include "SARibbonCore.h"#g' \
    "$TMP_DIR/SARibbonCore.cpp"
sed -i -E 's#include <SARibbonCore/[A-Za-z0-9_]+\.(h|hpp)>#include "SARibbonWidgets.h"#g' \
    "$TMP_DIR/SARibbonWidgets.cpp"

# No relative or namespaced include may survive in the products.
if grep -n '#include "\.\./' "$TMP_DIR"/*.h "$TMP_DIR"/*.cpp >/dev/null 2>&1; then
    echo "ERROR: unresolved relative includes left in the products:" >&2
    grep -n '#include "\.\./' "$TMP_DIR"/*.h "$TMP_DIR"/*.cpp >&2
    exit 1
fi
if grep -n '<SARibbonCore/' "$TMP_DIR"/*.cpp >/dev/null 2>&1; then
    echo "ERROR: unresolved <SARibbonCore/...> includes left in the cpp products" >&2
    exit 1
fi
grep -q 'SA_RIBBON_CORE_H' "$TMP_DIR/SARibbonCore.h" || {
    echo "ERROR: SARibbonCore.h does not carry the expected include guard" >&2
    exit 1
}
grep -q 'SA_RIBBON_WIDGETS_H' "$TMP_DIR/SARibbonWidgets.h" || {
    echo "ERROR: SARibbonWidgets.h does not carry the expected include guard" >&2
    exit 1
}

# LF -> CRLF (strip a possible existing \r first, so re-runs never double it)
convert_to_crlf() {
    local file="$1"
    awk '{ sub(/\r$/, ""); printf "%s\r\n", $0 }' "$file" > "${file}.tmp"
    mv "${file}.tmp" "$file"
}
for f in SARibbonCore.h SARibbonCore.cpp SARibbonWidgets.h SARibbonWidgets.cpp; do
    convert_to_crlf "$TMP_DIR/$f"
done

# Replace the committed-tree products only after everything succeeded.
for f in SARibbonCore.h SARibbonCore.cpp SARibbonWidgets.h SARibbonWidgets.cpp; do
    mv -f "$TMP_DIR/$f" "$DEST/$f"
done

echo ""
echo "==> amalgamated products"
for f in SARibbonCore.h SARibbonCore.cpp SARibbonWidgets.h SARibbonWidgets.cpp; do
    printf '    src/%-20s %s bytes\n' "$f" "$(wc -c < "$DEST/$f" | tr -d ' ')"
done
echo ""
echo "Done. The products in src/ are generated - do not edit them by hand."

# Wait only on an interactive terminal; CI must never hang.
if [ "$PAUSE" -eq 1 ] && [ -t 0 ]; then
    echo "Press any key to continue"
    read -r -n 1
fi
