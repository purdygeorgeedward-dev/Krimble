#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Small deterministic runtime smoke fixture; never modifies user artwork."""
import sys
from PIL import Image, ImageChops

def fixture():
    img = Image.new("RGB", (32, 24))
    img.putdata([(25 + 6*x, 40 + 7*y, 30 + ((x ^ y) * 5))
                 for y in range(24) for x in range(32)])
    return img

if len(sys.argv) != 3:
    raise SystemExit("Usage: krimble-smoke.py create|verify output.png")
mode, path = sys.argv[1:]
if mode == "create":
    fixture().save(path, "PNG")
elif mode == "verify":
    with Image.open(path) as image:
        image.load()
        assert image.format == "PNG", image.format
        assert image.size == (32, 24), image.size
        rgb = image.convert("RGB")
        difference = ImageChops.difference(fixture(), rgb)
        # PNG is lossless, but the platform may convert the source ICC profile.
        # A generous bound detects blank/substituted output while accepting
        # slight profile-rounding differences.
        assert max(hi for lo, hi in difference.getextrema()) <= 12, difference.getextrema()
        print("PASS: exported PNG dimensions and pixel values match the input")
else:
    raise SystemExit("Unknown mode: " + mode)
