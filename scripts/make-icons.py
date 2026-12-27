#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Draw the launcher icons (icons/<size>/harbour-zappy.png, docs/icon/ for the stores): a warm red-to-orange rounded square
with a white TV screen, a play mark in it and a small lightning zap. Needs Pillow."""
import os
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIZES = (86, 108, 128, 172, 256)
STORE_SIZES = (512, 1024)
SCALE = 4


def gradient(s, top, bottom):
    img = Image.new("RGBA", (s, s))
    d = ImageDraw.Draw(img)
    for y in range(s):
        t = y / (s - 1)
        c = tuple(int(top[i] + (bottom[i] - top[i]) * t) for i in range(3)) + (255,)
        d.line([(0, y), (s, y)], fill=c)
    return img


def draw(size):
    s = size * SCALE
    pad = s * 0.04
    mask = Image.new("L", (s, s), 0)
    ImageDraw.Draw(mask).rounded_rectangle((pad, pad, s - pad, s - pad), radius=s * 0.24, fill=255)
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    img.paste(gradient(s, (232, 62, 76), (247, 148, 44)), (0, 0), mask)
    d = ImageDraw.Draw(img)
    white = (255, 255, 255, 255)
    # TV screen (outline) with feet
    x0, y0, x1, y1 = s * 0.18, s * 0.26, s * 0.82, s * 0.70
    d.rounded_rectangle((x0, y0, x1, y1), radius=s * 0.07, outline=white, width=int(s * 0.055))
    d.line([(s * 0.40, s * 0.76), (s * 0.60, s * 0.76)], fill=white, width=int(s * 0.05))
    # antennas
    d.line([(s * 0.50, y0), (s * 0.38, s * 0.13)], fill=white, width=int(s * 0.035))
    d.line([(s * 0.50, y0), (s * 0.62, s * 0.13)], fill=white, width=int(s * 0.035))
    # play triangle
    cx, cy, r = s * 0.51, s * 0.48, s * 0.12
    d.polygon([(cx - r * 0.75, cy - r), (cx - r * 0.75, cy + r), (cx + r, cy)], fill=white)
    return img.resize((size, size), Image.LANCZOS)


for size in SIZES:
    out = os.path.join(ROOT, "icons", f"{size}x{size}")
    os.makedirs(out, exist_ok=True)
    draw(size).save(os.path.join(out, "harbour-zappy.png"))
# Large versions for the Jolla Store and Chum listings (not packaged).
for size in STORE_SIZES:
    out = os.path.join(ROOT, "docs", "icon")
    os.makedirs(out, exist_ok=True)
    draw(size).save(os.path.join(out, f"harbour-zappy-{size}.png"))
print("icons written")
