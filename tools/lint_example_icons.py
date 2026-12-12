#!/usr/bin/env python3
"""Lint the MainWindowExample icon design sources against icon/DESIGN.md.

Errors are things that break the design language or the generator (unknown colour, wrong canvas,
forbidden SVG feature, sub-2px hairlines); warnings are things a reviewer has to look at (the glyph
does not fill the canvas, too many primitives, clipped by the canvas edge).

    python tools/lint_example_icons.py                 # icon/src
    python tools/lint_example_icons.py --gallery       # icon/gallery/src
    python tools/lint_example_icons.py --names file-new,folder-cog
    python tools/lint_example_icons.py --quiet         # only errors and the summary

Needs PySide6 (or PyQt6) for the geometry checks; without it only the static checks run.
"""

import argparse
import os
import re
import sys
import xml.etree.ElementTree as ET

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_example_icons import HEX_COLOR_RE, ROOT, TOKEN_NAMES, TOKENS  # noqa: E402

try:
    from PySide6.QtCore import QByteArray, QRectF
    from PySide6.QtGui import QGuiApplication, QImage, QPainter
    from PySide6.QtSvg import QSvgRenderer

    HAVE_QT = True
except ImportError:  # pragma: no cover
    try:
        from PyQt6.QtCore import QByteArray, QRectF
        from PyQt6.QtGui import QGuiApplication, QImage, QPainter
        from PyQt6.QtSvg import QSvgRenderer

        HAVE_QT = True
    except ImportError:
        HAVE_QT = False

SVG_NS = "{http://www.w3.org/2000/svg}"
ALLOWED_ELEMENTS = {"svg", "g", "path", "rect", "circle", "ellipse", "line", "polyline", "polygon"}
FORBIDDEN_ATTRS = {
    "style", "filter", "mask", "clip-path", "opacity", "fill-opacity", "stroke-opacity",
    "class", "href", "xlink:href",
}
SCALE_RE = re.compile(r"scale\(\s*(-?[0-9.]+)")

CANVASES = {
    "icon": {"viewBox": "0 0 24 24", "min_side": 17.0, "max_primitives": 9},
    "gallery": {"viewBox": "0 0 64 64", "min_side": 46.0, "max_primitives": 12},
    # Document thumbnails are 48x64 portrait pages, see DESIGN.md section 3
    "template": {"viewBox": "0 0 48 64", "min_side": 34.0, "max_primitives": 14},
}

# Names that use the template canvas even though they live in icon/src
TEMPLATE_NAMES = ("template-",)


def local_name(tag):
    return tag.split("}", 1)[1] if "}" in tag else tag


def static_checks(path, canvas, errors, warnings):
    with open(path, "r", encoding="utf-8") as handle:
        text = handle.read()
    try:
        root = ET.fromstring(text)
    except ET.ParseError as exc:
        errors.append(f"XML parse error: {exc}")
        return
    if local_name(root.tag) != "svg":
        errors.append("root element is not <svg>")
        return
    if root.get("viewBox") != canvas["viewBox"]:
        errors.append(f'viewBox is "{root.get("viewBox")}", expected "{canvas["viewBox"]}"')
    if root.get("fill") != "none":
        errors.append('root <svg> must carry fill="none"')

    for color in set(HEX_COLOR_RE.findall(text)):
        key = color.upper()
        if len(key) == 4:  # #abc -> #aabbcc
            key = "#" + "".join(c * 2 for c in key[1:])
        if key not in TOKENS:
            errors.append(f"colour {color} is not a token (allowed: {', '.join(TOKEN_NAMES)})")

    primitives = 0
    for element in root.iter():
        name = local_name(element.tag)
        if name not in ALLOWED_ELEMENTS:
            errors.append(f"element <{name}> is not allowed")
            continue
        if name in ("path", "rect", "circle", "ellipse", "line", "polyline", "polygon"):
            primitives += 1
        for attr, value in element.attrib.items():
            attr = local_name(attr)
            if attr in FORBIDDEN_ATTRS:
                errors.append(f'<{name}> uses forbidden attribute {attr}="{value}"')
            if attr == "stroke-width":
                try:
                    width = float(value)
                except ValueError:
                    errors.append(f'stroke-width "{value}" is not a number')
                    continue
                if width < 2.0:
                    errors.append(f"stroke-width {width} is below 2.0 (hairline at 20px)")
            if attr == "transform":
                for factor in SCALE_RE.findall(value):
                    if abs(float(factor)) < 0.999:
                        warnings.append(f"transform scale({factor}) shrinks details below 2 units")
        if element is not root and element.get("fill") is None and element.get("stroke") is None:
            warnings.append(f"<{name}> has neither fill nor stroke")
    if primitives > canvas["max_primitives"]:
        warnings.append(f"{primitives} primitives (budget {canvas['max_primitives']})")


def geometry_checks(path, canvas, warnings, info):
    if not HAVE_QT:
        return
    with open(path, "r", encoding="utf-8") as handle:
        text = handle.read()
    scale = 8
    view = canvas["viewBox"].split()
    vb_w, vb_h = float(view[2]), float(view[3])
    side_w = int(vb_w) * scale
    side_h = int(vb_h) * scale
    renderer = QSvgRenderer(QByteArray(text.encode("utf-8")))
    if not renderer.isValid():
        warnings.append("Qt cannot render this SVG")
        return
    image = QImage(side_w, side_h, QImage.Format_ARGB32_Premultiplied)
    image.fill(0x00000000)
    painter = QPainter(image)
    painter.setRenderHint(QPainter.Antialiasing, True)
    renderer.render(painter, QRectF(0, 0, side_w, side_h))
    painter.end()

    bits = image.constBits()
    stride = image.bytesPerLine()
    buf = bytes(bits)
    min_x, min_y, max_x, max_y = side_w, side_h, -1, -1
    inked = 0
    for y in range(side_h):
        row = buf[y * stride:y * stride + side_w * 4]
        for x in range(side_w):
            if row[x * 4 + 3] > 16:
                inked += 1
                if x < min_x:
                    min_x = x
                if x > max_x:
                    max_x = x
                if y < min_y:
                    min_y = y
                if y > max_y:
                    max_y = y
    if max_x < 0:
        warnings.append("renders nothing")
        return
    unit = side_w / vb_w
    left, top = min_x / unit, min_y / unit
    right, bottom = (max_x + 1) / unit, (max_y + 1) / unit
    width, height = right - left, bottom - top
    info.append(f"bbox {left:.1f},{top:.1f} .. {right:.1f},{bottom:.1f}  size {width:.1f}x{height:.1f}  ink {inked * 100.0 / (side_w * side_h):.0f}%")
    if left < 0.2 or top < 0.2 or right > vb_w - 0.2 or bottom > vb_h - 0.2:
        warnings.append("glyph touches the canvas edge (clipped or about to be)")
    if width < canvas["min_side"] and height < canvas["min_side"]:
        warnings.append(f"glyph only fills {width:.1f}x{height:.1f} of {vb_w:.0f}x{vb_h:.0f} (want >= {canvas['min_side']:.0f} on its long side)")
    if min(width, height) < canvas["min_side"] * 0.47:
        warnings.append(f"glyph is only {min(width, height):.1f} units thick on its short side (want >= {canvas['min_side'] * 0.47:.0f})")


def canvas_for(name, default):
    """Templates are portrait documents even though they live in icon/src."""
    if default is CANVASES["icon"] and name.startswith(TEMPLATE_NAMES):
        return CANVASES["template"]
    return default


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--src")
    parser.add_argument("--gallery", action="store_true")
    parser.add_argument("--names")
    parser.add_argument("--quiet", action="store_true")
    args = parser.parse_args()

    if args.gallery:
        src = os.path.join(ROOT, "example", "MainWindowExample", "icon", "gallery", "src")
        canvas = CANVASES["gallery"]
    else:
        src = args.src or os.path.join(ROOT, "example", "MainWindowExample", "icon", "src")
        canvas = CANVASES["icon"]
    if args.names:
        names = [n.strip() + ".svg" for n in args.names.split(",") if n.strip()]
    else:
        names = sorted(f for f in os.listdir(src) if f.lower().endswith(".svg"))

    if HAVE_QT:
        QGuiApplication(sys.argv)  # noqa: F841
    error_count = warning_count = 0
    for name in names:
        path = os.path.join(src, name)
        file_canvas = canvas_for(name, canvas)
        errors, warnings, info = [], [], []
        static_checks(path, file_canvas, errors, warnings)
        geometry_checks(path, file_canvas, warnings, info)
        if errors or warnings or (info and not args.quiet):
            print(f"{name}")
            for line in info:
                if not args.quiet:
                    print(f"    {line}")
            for line in warnings:
                print(f"    warning: {line}")
            for line in errors:
                print(f"    ERROR:   {line}")
        error_count += len(errors)
        warning_count += len(warnings)
    print(f"{len(names)} icons: {error_count} error(s), {warning_count} warning(s)")
    return 1 if error_count else 0


if __name__ == "__main__":
    sys.exit(main())
