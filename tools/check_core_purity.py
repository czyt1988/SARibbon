#!/usr/bin/env python3
"""Core purity gate for SARibbon 3.0 (plan-01 S9 / v2 section 6.2).

Scans src/core (or any directory) for QtWidgets/QtQuick contamination:

* module layer (hard gate): #include of QWidget, QApplication, QStyle,
  QStyledItemDelegate, any Q*Layout class, QQuickItem, the QQml family,
  QAction (Qt5 QtWidgets), plus modular include paths <QtWidgets/...> and
  <QtQuick/...>. Prefix matching: 'QApplication' also catches
  QApplicationStyle hints; 'QQuickItem' catches derived header names.
* lexical layer: bare type usages qApp / QApplication:: / QWidget / QLayout
  with word boundaries (over-matching is preferred over under-matching).

Comments are stripped before the lexical layer runs: prose that mentions a
forbidden name ("hands the QWidget to the viewport") documents the boundary,
it cannot create a QtWidgets dependency, and a fully commented-out include
cannot be compiled either. Only code is gated. String and character literals
are kept verbatim so '//' inside a literal is not mistaken for a comment.

Explicitly legal QtGui names that must NOT be flagged: QGuiApplication,
QScreen, QFontMetrics, QColor, QIcon (they do not share a forbidden prefix).

Exit code 1 on the first violation report (all violations are printed).
Standard library only (re/os/sys/argparse/pathlib).
"""
import argparse
import os
import re
import sys

DEFAULT_FORBID_INCLUDE = [
    "QWidget",
    "QApplication",
    "QStyle",
    "QStyledItemDelegate",
    "QLayout",
    "QAction",
    "QQuickItem",
    "QQuickPaintedItem",
    "QQml",
    "<QtWidgets/",
    "<QtQuick/",
]

# QtGui names that merely share a prefix with a forbidden QtWidgets name:
# QStyleHints (QtGui) must NOT be flagged by the "QStyle" rule, so include
# rules match the basename exactly OR with a QtWidgets-style suffix boundary
# (forbidden::QWidget also catches QWidgetItem-style derived header names via
# the exact-prefix + capital-letter heuristic below).
EXPLICIT_LEGAL_INCLUDES = {
    "QStyleHints",
    "QGuiApplication",
    "QScreen",
    "QFontMetrics",
    "QFontMetricsF",
    "QColor",
    "QIcon",
    "QPixmap",
}

# QLayout family regex: QLayout itself plus QGridLayout/QVBoxLayout/QBoxLayout/
# QFormLayout/QStackedLayout/... (v2 section 3.7 "QLayout and the Q*Layout family")
LAYOUT_FAMILY = re.compile(r"^Q[A-Za-z]*Layout$")

FORBID_LEXICAL = [
    re.compile(r"\bqApp\b"),
    re.compile(r"\bQApplication::"),
    re.compile(r"\bQWidget\b"),
    re.compile(r"\bQLayout\b"),
]

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*(?:<([^>]+)>|"([^"]+)")')

SCAN_EXTS = (".h", ".hpp", ".cpp")


def check_include_target(target: str, forbidden: list, legal: set) -> str | None:
    """Return the violated rule if the include target is forbidden."""
    base = os.path.basename(target)
    if base in EXPLICIT_LEGAL_INCLUDES or base in legal:
        return None
    for rule in forbidden:
        if rule.startswith("<"):
            if target.startswith(rule[1:]):
                return rule
        else:
            # bare class-name match: exact name, or prefix followed by an
            # uppercase letter (QApplication -> QApplicationStyle-like derived
            # names; QWidget -> QWidgetItem), so QStyle does not hit QStyleHints
            if base == rule or (
                base.startswith(rule) and len(base) > len(rule) and base[len(rule)].isupper()
            ):
                return rule
            if LAYOUT_FAMILY.match(base):
                return f"{base} (Q*Layout family)"
    return None


def strip_comments(text: str) -> str:
    """Blank out C/C++ comments while keeping every byte offset and newline.

    Comments are documentation, not dependencies: a QML source may legitimately
    say "对应 widgets 侧把 QWidget 交给 viewport" without importing QtWidgets.
    Blanking (instead of deleting) keeps line numbers usable in reports.
    String/char literals are copied verbatim so '//' in a URL is not a comment.
    """
    out = []
    i = 0
    n = len(text)
    state = "code"  # code | line | block | literal
    quote = ""
    while i < n:
        c = text[i]
        nxt = text[i + 1] if (i + 1) < n else ""
        if state == "code":
            if c == "/" and nxt == "/":
                state = "line"
                out.append("  ")
                i += 2
            elif c == "/" and nxt == "*":
                state = "block"
                out.append("  ")
                i += 2
            elif c in "\"'":
                state = "literal"
                quote = c
                out.append(c)
                i += 1
            else:
                out.append(c)
                i += 1
        elif state == "line":
            out.append("\n" if c == "\n" else " ")
            if c == "\n":
                state = "code"
            i += 1
        elif state == "block":
            if c == "*" and nxt == "/":
                state = "code"
                out.append("  ")
                i += 2
            else:
                out.append("\n" if c == "\n" else " ")
                i += 1
        else:  # literal
            out.append(c)
            if c == "\\" and (i + 1) < n:
                out.append(text[i + 1])
                i += 2
                continue
            if c == quote:
                state = "code"
            i += 1
    return "".join(out)


def scan_file(path: str, forbidden: list, legal: set) -> list:
    violations = []
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        text = f.read()
    raw_lines = text.split("\n")
    code_lines = strip_comments(text).split("\n")
    for lineno, code in enumerate(code_lines, 1):
        raw = raw_lines[lineno - 1] if (lineno - 1) < len(raw_lines) else code
        m = INCLUDE_RE.match(code)
        if m:
            target = m.group(1) or m.group(2)
            hit = check_include_target(target, forbidden, legal)
            if hit:
                violations.append(
                    f"{path}:{lineno}: forbidden include <{target}> (rule: {hit})"
                )
                continue
        for rx in FORBID_LEXICAL:
            if rx.search(code):
                violations.append(
                    f"{path}:{lineno}: forbidden token /{rx.pattern}/ in: {raw.strip()[:100]}"
                )
    return violations


def main() -> int:
    parser = argparse.ArgumentParser(description="SARibbon core purity scanner")
    parser.add_argument("directory", help="directory to scan (e.g. src/core)")
    parser.add_argument(
        "--forbid-include",
        nargs="*",
        default=DEFAULT_FORBID_INCLUDE,
        help="include rules (prefix or <Mod/ match), default: core module list",
    )
    parser.add_argument(
        "--allow-include",
        nargs="*",
        default=[],
        help="names removed from the forbid list for this scan (e.g. the QML "
        "module scans the QAction family through SARibbonQmlActionCompat.h, "
        "contract D5 pinned face; the core list itself never allows them)",
    )
    args = parser.parse_args()

    # --allow-include adds base names to the legal set for THIS scan (they
    # are checked before every forbid rule, including the <QtWidgets/ prefix
    # rule); the core module list never passes it
    legal = set(args.allow_include)

    root = args.directory
    if not os.path.isdir(root):
        print(f"error: {root} is not a directory", file=sys.stderr)
        return 2

    violations = []
    for dirpath, _dirnames, filenames in os.walk(root):
        for name in sorted(filenames):
            if name.endswith(SCAN_EXTS):
                violations.extend(scan_file(os.path.join(dirpath, name), args.forbid_include, legal))

    if violations:
        print(f"core purity check FAILED: {len(violations)} violation(s)")
        for v in violations:
            print(v)
        return 1
    print(f"core purity check passed: {root} is clean")
    return 0


if __name__ == "__main__":
    sys.exit(main())
