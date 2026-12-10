#!/usr/bin/env bash
#
# 重新生成 SARibbon 单文件版：src/SARibbon.h + src/SARibbon.cpp
#
# 两步：
#   1. tools/gen_qrc.py 用 rcc 从 src/SARibbonBar/SARibbonResource.qrc 重新生成
#      tools/qrc_SARibbonResource_Datas.cpp / _version3.cpp 两个资源快照；
#   2. Amalgamate.exe 按 tools/amalgamate/ 下的模板把全部头文件/源文件合并。
#
# 资源快照不再需要手工从构建目录拷贝：改完 .qrc 或资源文件后直接运行本脚本即可。
# Amalgamate.exe 是 Windows 程序，本脚本需要在 Git Bash / MSYS2 中运行；Windows
# PowerShell 下用 tools/Amalgamate.ps1（功能相同）。
#
# 用法：
#   ./tools/Amalgamate.sh                  # 生成资源快照 + 合并
#   ./tools/Amalgamate.sh --skip-resources # 跳过 rcc，用现有快照直接合并
#   ./tools/Amalgamate.sh --pause          # 结束后等待按键（双击运行时看输出）
#
set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
REPO_ROOT=$(cd "$SCRIPT_DIR/.." && pwd)
AMALGAMATE_EXE="$SCRIPT_DIR/Amalgamate.exe"

usage() {
    cat <<'EOF'
Usage: tools/Amalgamate.sh [options]

  (no option)         regenerate the embedded resource snapshot, then amalgamate
  --skip-resources    reuse the committed snapshot and only run Amalgamate.exe
  --pause, -p         wait for a key press before exiting
  -h, --help          show this help
EOF
}

SKIP_RESOURCES=0
PAUSE=0
while [ $# -gt 0 ]; do
    case "$1" in
        --skip-resources) SKIP_RESOURCES=1 ;;
        --pause | -p) PAUSE=1 ;;
        -h | --help) usage; exit 0 ;;
        *)
            echo "[error] unknown argument: $1" >&2
            usage >&2
            exit 2
            ;;
    esac
    shift
done

if [ ! -f "$AMALGAMATE_EXE" ]; then
    echo "[error] missing $AMALGAMATE_EXE" >&2
    exit 1
fi

# Windows 程序需要 F:/... 形式的路径；Git Bash / MSYS2 下用 cygpath 转换，
# 其他环境（纯 Linux 跑不了 Amalgamate.exe）保持原样。
winpath() {
    if command -v cygpath >/dev/null 2>&1; then
        cygpath -m "$1"
    else
        printf '%s' "$1"
    fi
}

# 统一成 CRLF（仓库里 .cpp/.h 都是 CRLF；awk 先去掉已有 \r 再补，避免重复）
to_crlf() {
    local file="$1"
    awk '{ sub(/\r$/, ""); printf "%s\r\n", $0 }' "$file" > "$file.tmp"
    mv "$file.tmp" "$file"
}

# ---- 1. 内嵌资源快照 ----
if [ "$SKIP_RESOURCES" -eq 0 ]; then
    PYTHON_CMD=()
    if [ -n "${PYTHON:-}" ]; then
        # PYTHON 可以是指向解释器的路径（允许含空格）；需要额外参数时请直接调用 gen_qrc.py
        PYTHON_CMD=("$PYTHON")
    else
        for candidate in python3 python; do
            if command -v "$candidate" >/dev/null 2>&1; then
                PYTHON_CMD=("$candidate")
                break
            fi
        done
        if [ ${#PYTHON_CMD[@]} -eq 0 ] && command -v py >/dev/null 2>&1; then
            PYTHON_CMD=(py -3)
        fi
    fi
    if [ ${#PYTHON_CMD[@]} -eq 0 ]; then
        echo "[error] python 3 not found; install it or use --skip-resources" >&2
        exit 1
    fi

    echo "==> regenerate embedded resource snapshot (rcc)"
    "${PYTHON_CMD[@]}" "$(winpath "$SCRIPT_DIR/gen_qrc.py")"
else
    echo "==> skip embedded resource snapshot (--skip-resources)"
fi

# ---- 2. Amalgamate ----
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/saribbon-amalgamate.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT

amalgamate_file() {
    local template="$1"
    local output="$2"
    local tmp_out="$TMP_DIR/$(basename "$output")"

    echo "==> amalgamate $(basename "$output")"
    # 先写到临时文件：Amalgamate 在输出与旧文件完全相同时返回 1，写到新文件
    # 可以保证退出码只表示真实失败；成功后再替换，避免失败时丢掉已有产物。
    if ! "$AMALGAMATE_EXE" \
        -i "$(winpath "$REPO_ROOT/src/SARibbonBar")" \
        -i "$(winpath "$REPO_ROOT/src/SARibbonBar/colorWidgets")" \
        -w "*.cpp;*.h;*.hpp" -s \
        "$(winpath "$template")" \
        "$(winpath "$tmp_out")"; then
        echo "[error] Amalgamate failed: $(basename "$template")" >&2
        exit 1
    fi
    if [ ! -s "$tmp_out" ]; then
        echo "[error] Amalgamate produced an empty file" >&2
        exit 1
    fi

    mv "$tmp_out" "$output"
    to_crlf "$output"
}

amalgamate_file "$SCRIPT_DIR/amalgamate/SARibbonAmalgamTemplate.h" "$REPO_ROOT/src/SARibbon.h"
amalgamate_file "$SCRIPT_DIR/amalgamate/SARibbonAmalgamTemplate.cpp" "$REPO_ROOT/src/SARibbon.cpp"

echo "==> result"
for file in "$REPO_ROOT/src/SARibbon.h" "$REPO_ROOT/src/SARibbon.cpp"; do
    printf '    %s (%s bytes)\n' "${file#"$REPO_ROOT"/}" "$(wc -c < "$file" | tr -d ' ')"
done
echo ""
echo "Done. src/SARibbon.h and src/SARibbon.cpp are generated - do not edit them by hand."

if [ "$PAUSE" -eq 1 ]; then
    read -n 1 -s -r -p "Press any key to continue..."
    echo ""
fi
