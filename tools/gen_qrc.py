#!/usr/bin/env python3
"""重新生成单文件合并版（amalgamate）使用的内嵌资源快照。

单文件版 ``src/SARibbon.cpp`` 通过 ``#include`` 把资源的 rcc 产物并进同一个翻译
单元，所以 ``SARibbonResource.qrc`` 里的资源必须先编译成 C++ 数组，再参与合并。
旧流程是手工把构建目录里生成的 ``qrc_*.cpp`` 拷到 ``tools/`` 下，资源增删时很
容易漏更新（新增主题的 qss/json 就曾经没有进入合并版）。本脚本用 rcc 一次生成：

* ``tools/qrc_SARibbonResource_Datas.cpp``    资源二进制数组（Qt 5.12+ 通用）
* ``tools/qrc_SARibbonResource_version3.cpp`` Qt 5.14+ 的注册函数（format v3）

``tools/qrc_SARibbonResource_version2.cpp`` 是 Qt 5.12/5.13 的固定样板：它不含
资源数据，只引用上面的数组，因此不随资源变化，由人工维护。脚本只校验它的初始化
函数名与 .qrc 文件名一致，防止改名后静默失配。

可重复生成：rcc 会把每个资源文件的 mtime 写进资源树（QResource::lastModified），
直接生成会因文件系统时间不同而产生无意义的差异。脚本先把资源复制到临时目录、
把 mtime 固定为 2020-01-01，再对临时 .qrc 调用 rcc，因此同样的资源内容总是得到
同样的字节。压缩算法固定为 zlib，保证 Qt 5.12 也能读取（Qt 6.8+ 默认可能是
zstd，低版本 Qt 读不了）。

用法::

    python tools/gen_qrc.py                       # 生成 / 刷新快照
    python tools/gen_qrc.py --check               # 只校验快照是否最新（过期退出码 1）
    python tools/gen_qrc.py --rcc D:/Qt/6.7.3/msvc2019_64/bin/rcc.exe
    python tools/gen_qrc.py --qt-bin D:/Qt/6.7.3/msvc2019_64

rcc 查找顺序：``--rcc`` / ``--qt-bin`` 与 ``QT_RCC`` / ``QT_BIN`` 环境变量显式
指定时直接使用（要求 Qt 5.14+）；否则先用仓库 ``build*/CMakeCache.txt`` 记录的
Qt，再退回 PATH 上的 ``rcc``、常见 Qt 安装目录（D:/Qt、C:/Qt、~/Qt）。
"""

from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import NoReturn

REPO_ROOT = Path(__file__).resolve().parent.parent
DEFAULT_QRC = REPO_ROOT / "src" / "SARibbonBar" / "SARibbonResource.qrc"
DEFAULT_OUT_DIR = REPO_ROOT / "tools"

# 2020-01-01T00:00:00Z，仅用于让 rcc 的 lastModified 字段可重复
FIXED_MTIME_NS = 1577836800 * 10**9

# 生成 format version 3 的初始化代码至少需要 Qt 5.14 的 rcc
MIN_RCC = (5, 14)

DATAS_NAME = "qrc_{stem}_Datas.cpp"
VERSION3_NAME = "qrc_{stem}_version3.cpp"
VERSION2_NAME = "qrc_{stem}_version2.cpp"

DATAS_HEADER = """\
/****************************************************************************
** 单文件合并版（src/SARibbon.cpp）的内嵌资源二进制数组。
** 本文件由 tools/gen_qrc.py 从 {qrc} 生成，请勿手工编辑；
** 增删改资源后重新运行 tools/Amalgamate.sh 或 tools/Amalgamate.ps1 即可。
** rcc: Qt {version} (format version 3, zlib)
*****************************************************************************/
"""

VERSION3_HEADER = """\
/****************************************************************************
** 单文件合并版内嵌资源在 Qt 5.14 及以上使用的注册函数（qRegisterResourceData v3）。
** 本文件由 tools/gen_qrc.py 从 {qrc} 生成，请勿手工编辑。
** Qt 5.12/5.13 使用 qrc_{stem}_version2.cpp 中的固定样板。
** rcc: Qt {version}
*****************************************************************************/
"""


def log(message: str) -> None:
    """输出进度。统一用 ASCII，避免 CI 的 cp1252 控制台报 UnicodeEncodeError。"""
    print(message, flush=True)


def die(message: str) -> NoReturn:
    raise SystemExit(f"[error] {message}")


def display(path: Path) -> str:
    """仓库内的文件显示相对路径，仓库外的显示绝对路径。"""
    try:
        return path.resolve().relative_to(REPO_ROOT).as_posix()
    except ValueError:
        return str(path)


def normalize_newlines(text: str) -> str:
    return text.replace("\r\n", "\n").replace("\r", "\n")


def to_crlf(text: str) -> str:
    return normalize_newlines(text).replace("\n", "\r\n")


def parse_version(text: str) -> tuple[int, int, int] | None:
    # rcc --version 在 Qt 6 下输出 "rcc 6.7.3"，没有 "version" 前缀
    match = re.search(r"(?:version\s+)?(\d+)\.(\d+)\.(\d+)", text)
    if not match:
        return None
    return tuple(int(part) for part in match.groups())  # type: ignore[return-value]


def rcc_in(path: Path) -> Path | None:
    """接受 rcc 可执行文件、Qt 的 bin 目录或 Qt 安装前缀目录。"""
    if path.is_file():
        return path
    if not path.is_dir():
        return None
    candidates = [
        path / "rcc.exe",
        path / "rcc",
        path / "bin" / "rcc.exe",
        path / "bin" / "rcc",
    ]
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    return None


def rcc_from_cache(cache: Path) -> Path | None:
    try:
        lines = cache.read_text(encoding="utf-8", errors="replace").splitlines()
    except OSError:
        return None
    for line in lines:
        match = re.match(r"^(?:Qt6_DIR|Qt5_DIR|QT_DIR):[^=]*=(.+)$", line.strip())
        if not match:
            continue
        cmake_dir = Path(match.group(1).strip())
        # <prefix>/lib/cmake/Qt6 -> <prefix>/bin
        for parent in cmake_dir.parents:
            candidate = rcc_in(parent / "bin")
            if candidate:
                return candidate
    return None


def rcc_from_common_roots() -> Path | None:
    """Windows 上最后兜底：扫描常见 Qt 安装根目录，取版本号最高的 rcc。"""
    if os.name != "nt":
        return None
    roots = [
        Path("D:/Qt"),
        Path("C:/Qt"),
        Path.home() / "Qt",
        Path(os.environ.get("ProgramFiles", "C:/Program Files")) / "Qt",
    ]
    found: list[tuple[tuple[int, int, int], str, Path]] = []
    for root in roots:
        if not root.is_dir():
            continue
        try:
            kits = list(root.glob("*/*/bin/rcc.exe"))
        except OSError:
            continue
        for rcc in kits:
            version = parse_version(rcc.parent.parent.name)
            if version and version >= MIN_RCC:
                found.append((version, rcc.as_posix(), rcc))
    if not found:
        return None
    # 版本号优先；同版本时 msvc 排在 mingw 前面（纯偏好，二者产物一致）
    found.sort(key=lambda item: (item[0], "msvc" in item[1]), reverse=True)
    return found[0][2]


def probe_version(rcc: Path) -> tuple[int, int, int] | None:
    try:
        result = subprocess.run(
            [str(rcc), "--version"],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=30,
        )
    except (OSError, subprocess.SubprocessError):
        return None
    return parse_version(result.stdout + result.stderr)


def find_rcc(explicit: str | None) -> tuple[Path, tuple[int, int, int]]:
    # 显式指定（命令行 / 环境变量）的路径优先，即使机器上还有更新的 Qt
    forced: list[Path] = []
    if explicit:
        rcc = rcc_in(Path(explicit))
        if not rcc:
            die(f"rcc not found at {explicit}")
        forced.append(rcc)
    for env_name in ("QT_RCC", "QT_BIN"):
        value = os.environ.get(env_name)
        if value:
            rcc = rcc_in(Path(value))
            if rcc:
                forced.append(rcc)

    if forced:
        for rcc in forced:
            version = probe_version(rcc)
            if not version:
                die(f"cannot determine the version of {rcc}")
            if version < MIN_RCC:
                die(
                    f"{rcc} is Qt {'.'.join(map(str, version))}; "
                    "Qt 5.14 or newer is required to generate format version 3."
                )
            return rcc, version

    # 自动查找按下列顺序取第一个可用的 rcc：先用仓库构建目录记录的 Qt（与项目
    # 实际编译用的 Qt 保持一致），再退回 PATH 和常见安装目录。
    candidates: list[Path] = []
    for cache in sorted(REPO_ROOT.glob("build*/CMakeCache.txt")):
        rcc = rcc_from_cache(cache)
        if rcc:
            candidates.append(rcc)
    which = shutil.which("rcc")
    if which:
        candidates.append(Path(which))
    fallback = rcc_from_common_roots()
    if fallback:
        candidates.append(fallback)

    seen: set[str] = set()
    for rcc in candidates:
        key = str(rcc).lower()
        if key in seen:
            continue
        seen.add(key)
        version = probe_version(rcc)
        if not version:
            continue
        if version < MIN_RCC:
            log(f"[skip] {rcc}: Qt {'.'.join(map(str, version))} is older than Qt 5.14")
            continue
        return rcc, version

    die(
        "no usable rcc found (Qt 5.14 or newer is required).\n"
        "  Pass one explicitly: python tools/gen_qrc.py --qt-bin D:/Qt/6.7.3/msvc2019_64\n"
        "  or configure a CMake build directory so build*/CMakeCache.txt records Qt."
    )


def prepare_qrc(qrc: Path, work_dir: Path) -> tuple[Path, int]:
    """复制 .qrc 引用的资源到临时目录（固定 mtime），返回临时 .qrc 和资源数量。"""
    try:
        tree = ET.parse(qrc)
    except ET.ParseError as exc:
        die(f"cannot parse {qrc}: {exc}")

    root = tree.getroot()
    count = 0
    for qresource in root.findall("qresource"):
        for entry in qresource.findall("file"):
            relative = (entry.text or "").strip()
            if not relative:
                die(f"{qrc}: <file> without a path")
            if Path(relative).is_absolute() or ".." in Path(relative).parts:
                die(f"{qrc}: unsupported <file> path: {relative}")
            source = (qrc.parent / relative).resolve()
            if not source.is_file():
                die(f"resource file not found: {relative} (from {qrc.name})")
            destination = work_dir / relative
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source, destination)
            os.utime(destination, ns=(FIXED_MTIME_NS, FIXED_MTIME_NS))
            # 资源名必须保持原样。临时文件的绝对路径只用于读取，所以显式写 alias；
            # 原 .qrc 若已有 alias 则保留（资源名本来就以 alias 为准）。
            if entry.get("alias") is None:
                entry.set("alias", relative.replace("\\", "/"))
            entry.text = destination.as_posix()
            count += 1

    temporary_qrc = work_dir / qrc.name
    tree.write(temporary_qrc, encoding="utf-8", xml_declaration=True)
    return temporary_qrc, count


def run_rcc(rcc: Path, version: tuple[int, int, int], qrc: Path, work_dir: Path) -> str:
    """对临时 .qrc 运行 rcc，返回生成的 C++ 文本（LF 换行）。"""
    output = work_dir / "qrc_generated.cpp"
    command = [
        str(rcc),
        "--name",
        qrc.stem,
        "--format-version",
        "3",
        # 固定 zlib：Qt 5.12 也能读；避免 Qt 6.8+ 选到 zstd
        "--compress-algo",
        "zlib",
        str(qrc),
        "-o",
        str(output),
    ]
    log(f"rcc: {rcc} (Qt {'.'.join(map(str, version))})")
    try:
        result = subprocess.run(
            command,
            cwd=work_dir,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
        )
    except OSError as exc:
        die(f"failed to run rcc: {exc}")
    if result.returncode != 0:
        die(f"rcc failed ({result.returncode}):\n{result.stdout}{result.stderr}")
    try:
        return normalize_newlines(output.read_text(encoding="utf-8"))
    except OSError as exc:
        die(f"rcc produced no output: {exc}")


def split_generated(text: str, work_dir: Path) -> tuple[list[str], list[str]]:
    """把 rcc 输出拆成“数组部分”和“初始化函数部分”。"""
    lines = text.split("\n")

    data_start = None
    init_start = None
    for index, line in enumerate(lines):
        stripped = line.strip()
        if data_start is None and stripped.startswith("static const unsigned char qt_resource_data[]"):
            data_start = index
        elif data_start is not None and stripped == "#ifdef QT_NAMESPACE":
            init_start = index
            break

    if data_start is None or init_start is None or init_start <= data_start:
        die(
            "unexpected rcc output layout: cannot locate the data arrays / init functions.\n"
            "Check whether the rcc version changed its output format."
        )

    data_body = lines[data_start:init_start]
    init_body = lines[init_start:]

    while data_body and not data_body[-1].strip():
        data_body.pop()
    while init_body and not init_body[0].strip():
        init_body.pop(0)
    if not data_body or not data_body[-1].strip().startswith("};"):
        die("unexpected rcc output layout: resource struct array does not end with '};'")

    # rcc 注释里是临时目录的绝对路径，换成相对 .qrc 的路径，保证跨机器可复现
    temporary_prefixes = {
        work_dir.as_posix().rstrip("/") + "/",
        str(work_dir).rstrip("\\/") + "\\",
    }

    def clean(line: str) -> str:
        for prefix in temporary_prefixes:
            line = line.replace(prefix, "")
        return line

    return [clean(line) for line in data_body], [clean(line) for line in init_body]


def terminate(lines: list[str]) -> str:
    return "\n".join(lines).rstrip("\n") + "\n"


def write_snapshot(path: Path, content: str, check: bool) -> bool:
    """写入（或校验）一个生成文件，返回内容是否已是最新。"""
    new_text = to_crlf(terminate(content.split("\n")))
    old_text = None
    if path.is_file():
        old_text = to_crlf(
            terminate(normalize_newlines(path.read_text(encoding="utf-8")).split("\n"))
        )

    if old_text == new_text:
        log(f"  [ok]    {display(path)} (up to date)")
        return True
    if check:
        log(f"  [stale] {display(path)}")
        return False

    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as handle:
        handle.write(new_text)
    size_kb = max(1, len(new_text.encode("utf-8")) // 1024)
    log(f"  [write] {display(path)} ({size_kb} KB)")
    return True


def verify_version2(out_dir: Path, stem: str) -> None:
    """Qt 5.12 的固定样板不由 rcc 生成，至少确认它的函数名还对得上。"""
    path = out_dir / VERSION2_NAME.format(stem=stem)
    if not path.is_file():
        die(f"missing Qt 5.12 boilerplate: {path.name}")
    text = path.read_text(encoding="utf-8", errors="replace")
    expected = f"qInitResources_{stem}"
    if expected not in text:
        die(
            f"{path.name} does not define {expected}.\n"
            "If the .qrc file was renamed, update this boilerplate by hand "
            "(it is the fixed Qt 5.12 initializer, not generated)."
        )


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Regenerate the embedded resource snapshot used by the amalgamated build.",
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument("--qrc", type=Path, default=DEFAULT_QRC, help="path to SARibbonResource.qrc")
    parser.add_argument("--out-dir", type=Path, default=DEFAULT_OUT_DIR, help="where to write qrc_*.cpp")
    parser.add_argument("--rcc", help="path to rcc(.exe) or a Qt bin directory")
    parser.add_argument("--qt-bin", dest="qt_bin", help="Qt bin directory or Qt installation prefix")
    parser.add_argument("--check", action="store_true", help="verify only; exit 1 if stale")
    args = parser.parse_args()

    qrc = args.qrc.resolve()
    if not qrc.is_file():
        die(f"qrc file not found: {qrc}")
    out_dir = args.out_dir.resolve()

    rcc, version = find_rcc(args.rcc or args.qt_bin)

    with tempfile.TemporaryDirectory(prefix="saribbon-qrc-") as tmp:
        work_dir = Path(tmp)
        temporary_qrc, resource_count = prepare_qrc(qrc, work_dir)
        text = run_rcc(rcc, version, temporary_qrc, work_dir)
        data_body, init_body = split_generated(text, work_dir)

    stem = qrc.stem
    version_text = ".".join(map(str, version))
    qrc_display = display(qrc)

    datas = DATAS_HEADER.format(qrc=qrc_display, version=version_text, stem=stem) + "\n" + terminate(data_body)
    version3 = VERSION3_HEADER.format(qrc=qrc_display, version=version_text, stem=stem) + "\n" + terminate(init_body)

    log(f"resources: {resource_count} file(s) from {qrc_display}")
    fresh = all(
        [
            write_snapshot(out_dir / DATAS_NAME.format(stem=stem), datas, args.check),
            write_snapshot(out_dir / VERSION3_NAME.format(stem=stem), version3, args.check),
        ]
    )
    verify_version2(out_dir, stem)

    if args.check and not fresh:
        log("[error] resource snapshot is stale; run python tools/gen_qrc.py")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
