#!/usr/bin/env python3
"""Generate the MSIX logo assets in packaging/msix/Assets from assets/icon-256.png.

Produces the standard Microsoft Store / MSIX tile set:
  StoreLogo.png                                              50x50
  Square44x44Logo.png                                        44x44
  Square44x44Logo.targetsize-24_altform-unplated.png         24x24
  Square44x44Logo.targetsize-48_altform-unplated.png         48x48
  Square150x150Logo.png                                      150x150
  Square310x310Logo.png                                      310x310
  Wide310x150Logo.png                                        310x150
  SplashScreen.png                                           620x300
"""
import os

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SRC = os.path.join(ROOT, "assets", "icon-256.png")
OUT = os.path.join(ROOT, "packaging", "msix", "Assets")

BG_TOP = (18, 28, 46)
BG_BOTTOM = (8, 14, 24)


def save_tile(img, name, size):
    img = img.convert("RGBA").resize((size, size), Image.LANCZOS)
    img.save(os.path.join(OUT, name), "PNG", optimize=True)


def vertical_gradient(size, top, bottom):
    w, h = size
    base = Image.new("RGB", (1, h))
    for y in range(h):
        t = y / max(h - 1, 1)
        base.putpixel((0, y), tuple(int(round(top[i] + (bottom[i] - top[i]) * t)) for i in range(3)))
    return base.resize((w, h))


def load_font(size):
    for path in (
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf",
    ):
        if os.path.exists(path):
            try:
                return ImageFont.truetype(path, size)
            except OSError:
                pass
    return ImageFont.load_default()


def wide_banner(icon, width, height, name, icon_size, title_size):
    canvas = vertical_gradient((width, height), BG_TOP, BG_BOTTOM).convert("RGBA")
    draw = ImageDraw.Draw(canvas)
    ic = icon.resize((icon_size, icon_size), Image.LANCZOS)
    ix = 28
    iy = (height - icon_size) // 2
    canvas.paste(ic, (ix, iy), ic)
    tx = ix + icon_size + 22
    max_w = width - tx - 14

    def fit_font(text, start_size):
        size = start_size
        while size > 9:
            f = load_font(size)
            if draw.textlength(text, font=f) <= max_w:
                return f, size
            size -= 1
        return load_font(9), 9

    title = "WSL GUI Manager"
    subtitle = "Lightweight WSL2 manager"
    font, tsize = fit_font(title, title_size)
    draw.text((tx, height // 2 - tsize // 2 - 8), title, font=font, fill=(240, 246, 255, 255))
    sub_font, ssize = fit_font(subtitle, max(title_size - 10, 12))
    draw.text((tx, height // 2 + tsize // 2 - 2), subtitle, font=sub_font, fill=(150, 170, 200, 255))
    canvas.save(os.path.join(OUT, name), "PNG", optimize=True)


def main():
    os.makedirs(OUT, exist_ok=True)
    icon = Image.open(SRC).convert("RGBA")
    save_tile(icon, "StoreLogo.png", 50)
    save_tile(icon, "Square44x44Logo.png", 44)
    save_tile(icon, "Square44x44Logo.targetsize-24_altform-unplated.png", 24)
    save_tile(icon, "Square44x44Logo.targetsize-48_altform-unplated.png", 48)
    save_tile(icon, "Square150x150Logo.png", 150)
    save_tile(icon, "Square310x310Logo.png", 310)
    wide_banner(icon, 310, 150, "Wide310x150Logo.png", 96, 26)
    wide_banner(icon, 620, 300, "SplashScreen.png", 172, 42)
    print("MSIX assets written to", OUT)


if __name__ == "__main__":
    main()
