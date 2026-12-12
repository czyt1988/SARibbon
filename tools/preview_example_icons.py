#!/usr/bin/env python3
"""Render contact sheets of the MainWindowExample icon sources with Qt's own SVG renderer.

The sheet is rendered straight from the design sources (icon/src, icon/gallery/src): the token
colours are resolved on the fly, so a preview never needs the generated light/dark folders and
what you see is exactly what the ribbon will paint (same QSvgRenderer, same anti-aliasing).

    python tools/preview_example_icons.py --out .shots/icons --mode both
    python tools/preview_example_icons.py --names file-new,file-open --mode both --zoom 4
    python tools/preview_example_icons.py --gallery --sizes 40 --big 160

Needs PySide6 (or PyQt6). Options:

    --src DIR       design source folder (default: example/MainWindowExample/icon/src)
    --gallery       shortcut for --src example/MainWindowExample/icon/gallery/src
    --out PATH      output png without extension (default: .shots/icon-preview); `--mode both`
                    writes PATH-light.png and PATH-dark.png
    --mode MODE     light | dark | both (default both)
    --names a,b     only these icons (names without .svg); `--filter SUBSTR` selects by substring
    --sizes 16,20   1:1 renders at these pixel sizes (default 16,20,32)
    --big N         vector inspection render at N px (default 96; 0 disables)
    --zoom K        additionally show the 20px render enlarged K times with nearest neighbour,
                    so the aliasing the user would see at 100% scaling is visible
    --cols N        icons per row (default 4)
"""

import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_example_icons import ROOT, TOKENS  # noqa: E402

try:
    from PySide6.QtCore import QByteArray, QRect, QRectF, Qt
    from PySide6.QtGui import QColor, QFont, QGuiApplication, QImage, QPainter
    from PySide6.QtSvg import QSvgRenderer
except ImportError:  # pragma: no cover - fallback for PyQt6 environments
    from PyQt6.QtCore import QByteArray, QRect, QRectF, Qt
    from PyQt6.QtGui import QColor, QFont, QGuiApplication, QImage, QPainter
    from PyQt6.QtSvg import QSvgRenderer


THEMES = {
    "light": {"bg": "#F3F3F3", "card": "#FFFFFF", "ink": "#1F2A37", "muted": "#6B7686"},
    "dark": {"bg": "#252526", "card": "#2D2D30", "ink": "#E7EDF6", "muted": "#9AA6B6"},
}


def resolve(text, mode):
    for token, repl in TOKENS.items():
        text = text.replace(token, repl[mode])
    return text


def svg_files(folder):
    return sorted(f for f in os.listdir(folder) if f.lower().endswith(".svg"))


def render_sheet(paths, mode, out_path, sizes, big, zoom, cols):
    theme = THEMES[mode]
    pad = 16
    label_h = 22
    cell_w = 12 + sum(s + 14 for s in sizes) + (big + 14 if big else 0) + (20 * zoom + 14 if zoom else 0)
    cell_h = label_h + max(max(sizes), big, 20 * zoom if zoom else 0) + 10
    rows = (len(paths) + cols - 1) // cols
    width = pad + cols * (cell_w + pad)
    height = pad + rows * (cell_h + pad)

    image = QImage(width, height, QImage.Format_ARGB32_Premultiplied)
    image.fill(QColor(theme["bg"]))
    p = QPainter(image)
    p.setRenderHint(QPainter.Antialiasing, True)
    p.setRenderHint(QPainter.TextAntialiasing, True)

    label_font = QFont("Segoe UI", 8)
    p.setFont(label_font)
    for index, path in enumerate(paths):
        cx = pad + (index % cols) * (cell_w + pad)
        cy = pad + (index // cols) * (cell_h + pad)
        p.setPen(Qt.NoPen)
        p.setBrush(QColor(theme["card"]))
        p.drawRoundedRect(QRect(cx, cy, cell_w, cell_h), 6, 6)
        p.setPen(QColor(theme["ink"]))
        p.drawText(QRect(cx + 8, cy + 2, cell_w - 16, label_h), Qt.AlignLeft | Qt.AlignVCenter,
                   os.path.basename(path))

        with open(path, "r", encoding="utf-8") as handle:
            payload = resolve(handle.read(), mode)
        renderer = QSvgRenderer(QByteArray(payload.encode("utf-8")))
        if not renderer.isValid():
            p.setPen(QColor("#E5484D"))
            p.drawText(QRect(cx, cy + label_h, cell_w, cell_h - label_h), Qt.AlignCenter, "INVALID SVG")
            continue

        x = cx + 10
        top = cy + label_h
        mid = top + (cell_h - label_h - 6) // 2
        for side in sizes:
            p.save()
            p.translate(x, mid - side // 2)
            renderer.render(p, QRectF(0, 0, side, side))
            p.restore()
            x += side + 14
        if big:
            p.save()
            p.translate(x, mid - big // 2)
            renderer.render(p, QRectF(0, 0, big, big))
            p.restore()
            x += big + 14
        if zoom:
            # 20px raster, enlarged with nearest neighbour: shows what the ribbon really paints
            small = QImage(20, 20, QImage.Format_ARGB32_Premultiplied)
            small.fill(QColor(theme["bg"]))
            sp = QPainter(small)
            sp.setRenderHint(QPainter.Antialiasing, True)
            renderer.render(sp, QRectF(0, 0, 20, 20))
            sp.end()
            p.save()
            p.translate(x, mid - (20 * zoom) // 2)
            p.setRenderHint(QPainter.SmoothPixmapTransform, False)
            p.drawImage(QRect(0, 0, 20 * zoom, 20 * zoom), small)
            p.restore()
    p.end()
    os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)
    image.save(out_path, "PNG")
    print(f"wrote {out_path} ({len(paths)} icons, {width}x{height})")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--src", default=os.path.join(ROOT, "example", "MainWindowExample", "icon", "src"))
    parser.add_argument("--gallery", action="store_true")
    parser.add_argument("--out", default=os.path.join(ROOT, ".shots", "icon-preview"))
    parser.add_argument("--mode", choices=("light", "dark", "both"), default="both")
    parser.add_argument("--names")
    parser.add_argument("--filter")
    parser.add_argument("--sizes", default="16,20,32")
    parser.add_argument("--big", type=int, default=96)
    parser.add_argument("--zoom", type=int, default=0)
    parser.add_argument("--cols", type=int, default=4)
    args = parser.parse_args()

    src = os.path.join(ROOT, "example", "MainWindowExample", "icon", "gallery", "src") if args.gallery else args.src
    if args.names:
        names = [n.strip() for n in args.names.split(",") if n.strip()]
        missing = [n for n in names if not os.path.isfile(os.path.join(src, n + ".svg"))]
        if missing:
            print("missing icons:", ", ".join(missing))
            return 2
        paths = [os.path.join(src, n + ".svg") for n in names]
    else:
        paths = [os.path.join(src, f) for f in svg_files(src)]
        if args.filter:
            paths = [p for p in paths if args.filter in os.path.basename(p)]
    if not paths:
        print("no icons selected")
        return 2

    sizes = [int(s) for s in args.sizes.split(",") if s.strip()]
    app = QGuiApplication(sys.argv)  # noqa: F841 - needed for fonts and the raster engine
    modes = ("light", "dark") if args.mode == "both" else (args.mode,)
    for mode in modes:
        out_path = f"{args.out}-{mode}.png" if args.mode == "both" else f"{args.out}.png"
        render_sheet(paths, mode, out_path, sizes, args.big, args.zoom, args.cols)
    return 0


if __name__ == "__main__":
    sys.exit(main())
