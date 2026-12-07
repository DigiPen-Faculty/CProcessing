#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 DigiPen Institute of Technology and CProcessing contributors

"""Draws the CProcessing starter icon: a bold "CP" in a rounded square.

    python tools/make_icon.py            # rewrites the icon files in templates/
    python tools/make_icon.py --sheet X  # writes a contact sheet of the sizes to X

The letters are drawn from shapes, not from a font, so the icon doesn't depend
on a font file and every size is drawn crisply from the same shapes (the small
sizes get slightly heavier letters, so they stay readable). It needs Pillow
(pip install pillow).

Writes:
  icon.png   256 x 256, for CP_System_SetWindowIcon (Windows, Linux, macOS)
  icon.ico   16 to 256 pixels in one file, for the Windows resource file
"""

import argparse
import os
import sys

from PIL import Image, ImageDraw

BACKGROUND = (30, 41, 128, 255)   # deep blue
LETTER_C = (255, 200, 50, 255)    # gold
LETTER_P = (255, 255, 255, 255)   # white

ICO_SIZES = [256, 128, 64, 48, 32, 24, 16]
SUPERSAMPLE = 8


def letter_shapes(size, weight):
    """The two letters as lists of ((x0, y0, x1, y1), radius, add) in a unit
    square that is `size` pixels, where add False means cut a hole."""
    s = size
    # The letters share one height and baseline; weight is the stroke
    # thickness as a fraction of the icon.
    top, bottom = 0.23 * s, 0.77 * s
    height = bottom - top
    stroke = weight * s
    gap = 0.06 * s
    width = 0.34 * s
    left = (s - (2 * width + gap)) / 2.0

    # C: a rounded block with a rounded hole, and the right side opened
    cx0, cx1 = left, left + width
    c_outer = ((cx0, top, cx1, bottom), 0.14 * s, True)
    c_inner = ((cx0 + stroke, top + stroke, cx1 + 0.2 * s, bottom - stroke), 0.05 * s, False)
    # open the right side between the arms: the hole already leaves them
    c = [c_outer, c_inner]

    # P: a stem and a bowl with a hole in it
    px0, px1 = left + width + gap, left + 2 * width + gap
    bowl_bottom = top + 0.62 * height
    p_outer = ((px0, top, px1, bowl_bottom), 0.14 * s, True)
    p_stem = ((px0, top + 0.14 * s, px0 + stroke, bottom), 0.025 * s, True)
    p_hole = ((px0 + stroke, top + stroke, px1 - stroke, bowl_bottom - stroke), 0.05 * s, False)
    p = [p_outer, p_stem, p_hole]
    return c, p


def draw_shapes(draw, shapes, color, clear):
    for (x0, y0, x1, y1), radius, add in shapes:
        fill = color if add else clear
        draw.rounded_rectangle((x0, y0, max(x1, x0), max(y1, y0)), radius=radius, fill=fill)


def render(size):
    """The icon at `size` pixels, drawn at a larger size and shrunk."""
    big = size * SUPERSAMPLE
    # Smaller icons get heavier letters
    weight = 0.105 if size >= 64 else (0.12 if size >= 32 else 0.14)

    image = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)

    # The square
    margin = 0.03 * big
    radius = 0.2 * big
    draw.rounded_rectangle((margin, margin, big - margin, big - margin), radius=radius, fill=BACKGROUND)

    # Each letter on its own layer, so a hole cuts only its own letter
    c_shapes, p_shapes = letter_shapes(big, weight)
    for shapes, color in ((c_shapes, LETTER_C), (p_shapes, LETTER_P)):
        layer = Image.new("RGBA", (big, big), (0, 0, 0, 0))
        ldraw = ImageDraw.Draw(layer)
        draw_shapes(ldraw, shapes, color, (0, 0, 0, 0))
        image = Image.alpha_composite(image, layer)

    return image.resize((size, size), Image.LANCZOS)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", default=None, help="write icon.png and icon.ico into this folder instead")
    parser.add_argument("--sheet", default=None, help="write a contact sheet of the sizes to this PNG and stop")
    args = parser.parse_args()

    images = {size: render(size) for size in ICO_SIZES}

    if args.sheet:
        # Row 1: every size as it is. Row 2: the small ones enlarged, to judge them.
        sheet = Image.new("RGBA", (900, 560), (235, 235, 235, 255))
        x = 10
        for size in ICO_SIZES:
            sheet.alpha_composite(images[size], (x, 10))
            x += size + 10
        x = 10
        for size in (48, 32, 24, 16):
            enlarged = images[size].resize((size * 5, size * 5), Image.NEAREST)
            sheet.alpha_composite(enlarged, (x, 290))
            x += size * 5 + 10
        sheet.save(args.sheet)
        return 0

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    if args.out:
        folders = {"ico": [args.out], "png": [args.out]}
    else:
        # The Visual Studio template and the CMake starter each have the .ico;
        # the PNG is in each assets folder (the CMake packages also copy the Visual Studio one)
        folders = {
            "ico": [os.path.join(root, "templates", "vs"), os.path.join(root, "templates", "cmake")],
            "png": [os.path.join(root, "templates", "vs", "assets"), os.path.join(root, "templates", "cmake", "assets")],
        }
    for folder in folders["png"]:
        os.makedirs(folder, exist_ok=True)
        images[256].save(os.path.join(folder, "icon.png"))
        print("wrote", os.path.join(folder, "icon.png"))
    for folder in folders["ico"]:
        os.makedirs(folder, exist_ok=True)
        images[256].save(
            os.path.join(folder, "icon.ico"),
            format="ICO",
            sizes=[(s, s) for s in ICO_SIZES],
            append_images=[images[s] for s in ICO_SIZES[1:]],
        )
        print("wrote", os.path.join(folder, "icon.ico"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
