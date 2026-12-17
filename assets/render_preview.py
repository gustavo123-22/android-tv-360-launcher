#!/usr/bin/env python3
"""Test the actual C layout on the host and draw its calls using xsdk's bitmap font.

Requires a native C compiler, Pillow, and the xsdk source tree (XSDK_ROOT).
This software preview cannot validate the Xbox GPU or physical video output.
"""
import os
from pathlib import Path
import re
import subprocess
import tempfile
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
XSDK = Path(os.environ.get("XSDK_ROOT", str(Path.home() / "xsdk")))
FONT = XSDK / "src" / "text_font.h"
OUT = ROOT / "assets" / "dashboard-preview.png"


def load_font(path):
    text = path.read_text(encoding="utf-8")
    codes = re.search(r"text_font_code_points\[.*?\]\s*=\s*\{(.*?)\};", text, re.S)
    rows = re.search(r"text_font_rows\[.*?\]\s*=\s*\{(.*?)\};", text, re.S)
    if not codes or not rows:
        raise ValueError(f"Unrecognized SDK font file: {path}")
    codepoints = [int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]+)", codes.group(1))]
    glyphs = []
    for chunk in re.findall(r"\{([^{}]+)\}", rows.group(1)):
        glyphs.append([int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]+)", chunk)])
    if len(codepoints) != len(glyphs) or any(len(g) != 20 for g in glyphs):
        raise ValueError("Unexpected SDK font table length")
    return dict(zip(codepoints, glyphs))


def main():
    font = load_font(FONT)
    with tempfile.TemporaryDirectory(prefix="tvhome360-test-") as tmp:
        binary = str(Path(tmp) / "host_render")
        subprocess.run([os.environ.get("CC", "cc"), "-std=c17", "-O2", "-Wall", "-Wextra",
                        "-Wno-unused-function", str(ROOT / "tests" / "host_render.c"),
                        "-o", binary], check=True)
        trace = subprocess.run([binary], capture_output=True, text=True, check=True)
        print(trace.stderr.strip())
    image = Image.new("RGB", (1280, 720), (6, 25, 31))
    draw = ImageDraw.Draw(image)
    for line in trace.stdout.splitlines():
        args, text = line.split("\t", 1)
        x, y, scale, color = args.split()
        x, y, scale, color = int(x), int(y), int(scale), int(color, 16)
        rgb = ((color >> 16) & 255, (color >> 8) & 255, color & 255)
        for char in text:
            glyph = font.get(ord(char), font[0])
            for row, bits in enumerate(glyph):
                for column in range(10):
                    if bits & (0x8000 >> column):
                        left, top = x + column * scale, y + row * scale
                        draw.rectangle((left, top, left + scale - 1, top + scale - 1), fill=rgb)
            x += 10 * scale
    image.save(OUT, optimize=True)
    print(f"Preview: {OUT}")


if __name__ == "__main__":
    main()
