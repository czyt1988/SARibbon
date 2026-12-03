#!/usr/bin/env python3
"""把 Python 绑定的版本号统一写成给定版本（发布时由 workflow 按 tag 调用）。

四个打包配置各自静态写着 ``[project] version``，发布时靠人记着改，一旦漏改就会把
旧版本号推到 PyPI（2.9.x 全线漏改，全部停在 2.8.0）。发布工作流改为在构建 wheel
之前用本脚本按 release tag 写入，tag 成为版本的唯一来源。

用法::

    python tools/sa_set_python_version.py 2.10.0            # 写入
    python tools/sa_set_python_version.py 2.10.0 --check    # 只校验，不一致则退出码 1
    python tools/sa_set_python_version.py --from-tag        # 从当前 git tag 取版本

只改 ``[project]`` 表里的 ``version`` 键，其他 ``version =``（如
``[tool.scikit-build] cmake.version``）不会被碰。

注意：运行时输出一律用 ASCII。CI 的 Windows runner 上 Python 的 stdout 是 cp1252，
打印中文会直接抛 UnicodeEncodeError（本脚本第一版就是这么在 CI 上挂掉的）。
"""

from __future__ import annotations

import argparse
import re
import subprocess
import sys

# 打包配置（相对仓库根目录）。缺失的文件跳过：两条长期线的目录布局一致，
# 但保留这个容错以免将来某个绑定被移除时脚本直接炸掉。
DEFAULT_FILES = [
    "pyproject.toml",           # PyQt5  → PyQtSARibbon
    "pyproject-pyqt6.toml",     # PyQt6 历史副本（当前构建用 pyqt6/pyproject.toml）
    "pyqt6/pyproject.toml",     # PyQt6  → PyQt6SARibbon
    "pyside6/pyproject.toml",   # PySide6 → PySideSARibbon
]

VERSION_RE = re.compile(r"^\d+\.\d+\.\d+([.\-+][0-9A-Za-z.\-+]+)?$")
TABLE_RE = re.compile(r"^\s*\[([^\[\]]+)\]\s*$")
VERSION_LINE_RE = re.compile(r"""^(?P<head>\s*version\s*=\s*)(?P<q>["'])(?P<value>[^"']*)(?P=q)(?P<tail>.*)$""")


def git_tag_version() -> str:
    try:
        tag = subprocess.check_output(
            ["git", "describe", "--tags", "--exact-match"], text=True, stderr=subprocess.DEVNULL
        ).strip()
    except (subprocess.CalledProcessError, FileNotFoundError):
        raise SystemExit("[error] --from-tag needs HEAD to be exactly on a tag")
    return tag[1:] if tag.startswith("v") else tag


def rewrite(path: str, version: str, check: bool) -> tuple[bool, str]:
    """返回 (是否已一致, 说明)。check=True 时不写文件。"""
    with open(path, "r", encoding="utf-8", newline="") as f:
        lines = f.read().splitlines(keepends=True)

    table = ""
    for i, line in enumerate(lines):
        m = TABLE_RE.match(line)
        if m:
            table = m.group(1).strip()
            continue
        if table != "project":
            continue
        m = VERSION_LINE_RE.match(line.rstrip("\r\n"))
        if not m:
            continue
        old = m.group("value")
        if old == version:
            return True, "already at target"
        if check:
            return False, f"mismatch (found {old})"
        eol = line[len(line.rstrip("\r\n")):]
        lines[i] = f"{m.group('head')}{m.group('q')}{version}{m.group('q')}{m.group('tail')}{eol}"
        with open(path, "w", encoding="utf-8", newline="") as f:
            f.write("".join(lines))
        return False, f"{old} -> {version}"

    raise SystemExit(f"[error] {path}: no version key under [project]")


def main() -> int:
    parser = argparse.ArgumentParser(description="Set the Python binding version from the release tag.")
    parser.add_argument("version", nargs="?", help="target version, e.g. 2.10.0")
    parser.add_argument("--from-tag", action="store_true", help="take the version from the current git tag")
    parser.add_argument("--check", action="store_true", help="verify only, exit 1 on mismatch")
    args = parser.parse_args()

    if args.from_tag:
        version = git_tag_version()
    elif args.version:
        version = args.version
    else:
        parser.error("either <version> or --from-tag is required")

    if not VERSION_RE.match(version):
        raise SystemExit(f"[error] bad version format: {version!r}")

    print(f"target version: {version}" + (" (check only)" if args.check else ""))
    mismatch = 0
    for path in DEFAULT_FILES:
        try:
            same, note = rewrite(path, version, args.check)
        except FileNotFoundError:
            print(f"  [skip] {path}: not found")
            continue
        if args.check and not same:
            mismatch += 1
        mark = "ok" if same else ("!!" if args.check else "set")
        print(f"  [{mark}] {path}: {note}")

    if args.check and mismatch:
        print(f"[error] {mismatch} binding config(s) do not match {version}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
