"""Draws the logo and writes the app icon, the README image and the copy embedded in the app.

Usage: python tools/make_logo.py   (needs Pillow)
"""
import math
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
SIZE = 1024
NAVY = (13, 18, 32)
TEAL = (45, 220, 194)
BLUE = (76, 112, 255)


def gradient(top_left, bottom_right):
    ramp = Image.linear_gradient("L").resize((SIZE, SIZE))
    diagonal = ImageChops.add(ramp, ramp.rotate(90), scale=2)
    return Image.composite(Image.new("RGB", (SIZE, SIZE), bottom_right), Image.new("RGB", (SIZE, SIZE), top_left), diagonal)


def mask():
    image = Image.new("L", (SIZE, SIZE), 0)
    return image, ImageDraw.Draw(image)


def smooth(shape, radius):
    """Rounds every corner of a mask, inner ones included."""
    return shape.filter(ImageFilter.GaussianBlur(radius)).point(lambda v: max(0, min(255, (v - 118) * 13)))


def controller():
    shape, draw = mask()
    draw.rounded_rectangle((232, 430, 792, 724), 110, fill=255)
    draw.polygon([(236, 520), (424, 668), (322, 838), (180, 822), (166, 700)], fill=255)
    draw.polygon([(788, 520), (600, 668), (702, 838), (844, 822), (858, 700)], fill=255)
    draw.ellipse((166, 716, 330, 866), fill=255)
    draw.ellipse((694, 716, 858, 866), fill=255)
    return smooth(shape, 26)


def details():
    shape, draw = mask()
    draw.rounded_rectangle((304, 528, 432, 566), 12, fill=255)  # D-pad
    draw.rounded_rectangle((349, 483, 387, 611), 12, fill=255)
    for x, y in ((656, 492), (656, 602), (601, 547), (711, 547)):  # Buttons
        draw.ellipse((x - 27, y - 27, x + 27, y + 27), fill=255)
    for x in (438, 586):  # Sticks
        draw.ellipse((x - 46, 606, x + 46, 698), fill=255)
    return shape


def stick_caps():
    shape, draw = mask()
    for x in (438, 586):
        draw.ellipse((x - 25, 627, x + 25, 677), fill=255)
    return shape


def link():
    """A cable that turns into radio waves: wired and wireless in one sign."""
    shape, draw = mask()
    draw.line([(512, 440), (512, 330)], fill=255, width=34)
    draw.ellipse((470, 262, 554, 346), fill=255)
    for radius, width in ((112, 34), (186, 34)):
        draw.arc((512 - radius, 304 - radius, 512 + radius, 304 + radius), 212, 328, fill=255, width=width)
        for angle in (212, 328):
            x = 512 + (radius - width / 2) * math.cos(math.radians(angle))
            y = 304 + (radius - width / 2) * math.sin(math.radians(angle))
            draw.ellipse((x - width / 2, y - width / 2, x + width / 2, y + width / 2), fill=255)
    return shape


def draw_logo():
    logo = gradient((26, 35, 60), NAVY)
    colour = gradient(TEAL, BLUE)
    glow = Image.composite(colour, Image.new("RGB", (SIZE, SIZE), NAVY), controller().filter(ImageFilter.GaussianBlur(70)).point(lambda v: v * 5 // 10))
    logo = ImageChops.lighter(logo, glow)
    logo.paste(colour, mask=link())
    logo.paste(colour, mask=controller())
    logo.paste(NAVY, mask=details())
    logo.paste(colour, mask=stick_caps())
    return logo


def rounded(image, radius):
    shape, draw = mask()
    draw.rounded_rectangle((0, 0, SIZE - 1, SIZE - 1), radius, fill=255)
    result = image.convert("RGBA")
    result.putalpha(shape)
    return result


def main():
    logo = draw_logo()
    logo.resize((256, 256), Image.LANCZOS).save(ROOT / "app/icon.jpg", quality=95, subsampling=0, progressive=False)
    badge = rounded(logo, 220)
    badge.resize((512, 512), Image.LANCZOS).save(ROOT / "assets/logo.png", optimize=True)
    small = badge.resize((50, 50), Image.LANCZOS)
    data = small.tobytes()
    lines = [", ".join(str(b) for b in data[i:i + 32]) for i in range(0, len(data), 32)]
    (ROOT / "app/source/ui/logo.hpp").write_text(
        "// Made by tools/make_logo.py\n#pragma once\n#include <cstdint>\n\nconstexpr int LogoSize = 50;\n"
        "constexpr uint8_t LogoPixels[LogoSize * LogoSize * 4] = {\n    " + ",\n    ".join(lines) + "};\n", encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
