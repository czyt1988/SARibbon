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
        raise SystemExit("[error] --from-tag 需要当前 HEAD 正好在一个 tag 上（发布提交打完 tag 后用）")
    return tag[1:] if tag.startswith("v") else tag


def rewrite(path: str, version: str, check: bool) -> tuple[bool, str, str]:
    """返回 (是否已一致, 旧版本, 说明)。check=True 时不写文件。"""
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
        eol = line[len(line.rstrip("\r\n")):]
        new_line = f"{m.group('head')}{m.group('q')}{version}{m.group('q')}{m.group('tail')}{eol}"
        if old == version:
            return True, old, "已是目标版本"
        if check:
            return False, old, "版本不一致"
        lines[i] = new_line
        with open(path, "w", encoding="utf-8", newline="") as f:
            f.write("".join(lines))
        return False, old, f"{old} -> {version}"

    raise SystemExit(f"[error] {path}: 没找到 [project] 表里的 version 键")


def _force_utf8_stdio() -> None:
    """Windows 的 CI 把 stdout 接成管道时默认用 cp1252，中文输出直接抛
    UnicodeEncodeError（run 47022584310 的所有 Windows 腿都死在这一步，构建还没
    开始）。这里显式切到 UTF-8；不支持 reconfigure 的替代流直接跳过。"""
    for stream in (sys.stdout, sys.stderr):
        try:
            stream.reconfigure(encoding="utf-8")
        except (AttributeError, ValueError):
            pass


def main() -> int:
    _force_utf8_stdio()
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("version", nargs="?", help="目标版本，如 2.10.0")
    parser.add_argument("--from-tag", action="store_true", help="从当前 git tag 取版本（v 前缀自动去掉）")
    parser.add_argument("--check", action="store_true", help="只校验不写入；有不一致时退出码 1")
    args = parser.parse_args()

    if args.from_tag:
        version = git_tag_version()
    elif args.version:
        version = args.version
    else:
        parser.error("需要 <version> 或者 --from-tag")

    if not VERSION_RE.match(version):
        raise SystemExit(f"[error] 版本号格式不对: {version!r}")

    print(f"目标版本: {version}" + ("（仅校验）" if args.check else ""))
    mismatch = 0
    for path in DEFAULT_FILES:
        try:
            same, old, note = rewrite(path, version, args.check)
        except FileNotFoundError:
            print(f"  [skip] {path}: 不存在")
            continue
        if args.check and not same:
            mismatch += 1
        mark = "ok" if same else ("!!" if args.check else "set")
        print(f"  [{mark}] {path}: {note}")

    if args.check and mismatch:
        print(f"[error] {mismatch} 个打包配置的版本与 {version} 不一致")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
