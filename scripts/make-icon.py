#!/usr/bin/env python3
"""Render the WSL GUI Manager icon set from the vector design.

Produces:
  assets/app.ico             16, 20, 24, 32, 48, 64, 128, 256 px
  assets/tray-running.ico    16, 20, 24, 32, 48 px (emerald status badge)
  assets/tray-stopped.ico    16, 20, 24, 32, 48 px (slate status badge)
  assets/icon-256.png        256 px preview
  assets/icon-preview.png    contact sheet for visual review

ICO entries below 256 px are written as 32-bit ARGB DIBs with an AND mask;
the 256 px entry is PNG-compressed.
"""
import os
import struct
from io import BytesIO

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
ASSETS = os.path.join(ROOT, "assets")

# Palette (matches assets/app-icon.svg)
BG_TOP = (31, 42, 60)
BG_BOTTOM = (10, 16, 28)
EDGE_LIGHT = (75, 95, 125)
ACCENT_A = (34, 211, 238)    # cyan-400
ACCENT_B = (99, 102, 241)    # indigo-500
ACCENT_C = (192, 132, 252)   # purple-400
PROMPT_A = (34, 211, 238)
PROMPT_B = (129, 140, 248)
PROMPT_C = (192, 132, 252)


def lerp_color(c1, c2, t):
    return tuple(int(round(c1[i] + (c2[i] - c1[i]) * t)) for i in range(3))


def gradient_array(size, c1, c2, direction="vertical"):
    """Return HxWx3 uint8 gradient array."""
    if direction == "vertical":
        t = np.linspace(0.0, 1.0, size, dtype=np.float32)[:, None]
        t = np.repeat(t, size, axis=1)
    elif direction == "horizontal":
        t = np.linspace(0.0, 1.0, size, dtype=np.float32)[None, :]
        t = np.repeat(t, size, axis=0)
    else:  # diagonal
        xs = np.linspace(0.0, 1.0, size, dtype=np.float32)[None, :]
        ys = np.linspace(0.0, 1.0, size, dtype=np.float32)[:, None]
        t = (xs + ys) * 0.5
    c1 = np.array(c1, dtype=np.float32)
    c2 = np.array(c2, dtype=np.float32)
    arr = c1[None, None, :] * (1.0 - t[..., None]) + c2[None, None, :] * t[..., None]
    return np.clip(arr, 0, 255).astype(np.uint8)


def gradient_mask(size, color_stops, direction="horizontal"):
    """Create an RGBA layer filled with a multi-stop gradient."""
    t = np.linspace(0.0, 1.0, size, dtype=np.float32)
    if direction == "vertical":
        t = np.repeat(t[:, None], size, axis=1)
    elif direction == "horizontal":
        t = np.repeat(t[None, :], size, axis=0)
    else:
        xs = np.linspace(0.0, 1.0, size, dtype=np.float32)[None, :]
        ys = np.linspace(0.0, 1.0, size, dtype=np.float32)[:, None]
        t = (xs + ys) * 0.5
    stops = color_stops
    out = np.zeros((size, size, 3), dtype=np.float32)
    for i in range(len(stops) - 1):
        p0, c0 = stops[i]
        p1, c1 = stops[i + 1]
        seg = np.clip((t - p0) / max(p1 - p0, 1e-6), 0.0, 1.0)
        active = ((t >= p0) & (t <= p1)).astype(np.float32)
        c0a = np.array(c0, dtype=np.float32)
        c1a = np.array(c1, dtype=np.float32)
        mix = c0a[None, None, :] * (1.0 - seg[..., None]) + c1a[None, None, :] * seg[..., None]
        out = np.where(active[..., None] > 0, mix, out)
    # Clamp outside the range to first/last color
    out = np.where((t < stops[0][0])[..., None], np.array(stops[0][1], dtype=np.float32)[None, None, :], out)
    out = np.where((t > stops[-1][0])[..., None], np.array(stops[-1][1], dtype=np.float32)[None, None, :], out)
    return Image.fromarray(np.clip(out, 0, 255).astype(np.uint8), "RGB").convert("RGBA")


def render_base(size):
    """Render the base app icon (no status badge) at the target pixel size."""
    ss = 8 if size <= 32 else 4
    S = size * ss
    k = S / 256.0

    canvas = Image.new("RGBA", (S, S), (0, 0, 0, 0))

    # Rounded square tile mask (r = 54 design units)
    radius = 54 * k
    tile_mask = Image.new("L", (S, S), 0)
    ImageDraw.Draw(tile_mask).rounded_rectangle([8 * k, 8 * k, 248 * k, 248 * k], radius=radius, fill=255)

    bg = Image.fromarray(gradient_array(S, BG_TOP, BG_BOTTOM, "vertical"), "RGB").convert("RGBA")
    canvas.paste(bg, (0, 0), tile_mask)

    # Subtle grid (only at 32 px and above)
    if size >= 32:
        grid = Image.new("RGBA", (S, S), (0, 0, 0, 0))
        gd = ImageDraw.Draw(grid)
        alpha = 50 if size >= 48 else 34
        grid_color = (100, 116, 139, alpha)
        line_w = max(1, int(round(1.5 * k)))
        for pos in (72, 120, 168, 216):
            gd.line([(8 * k, pos * k), (248 * k, pos * k)], fill=grid_color, width=line_w)
            gd.line([(pos * k, 8 * k), (pos * k, 248 * k)], fill=grid_color, width=line_w)
        canvas.paste(grid, (0, 0), Image.composite(grid.split()[3], Image.new("L", (S, S), 0), tile_mask))

    # Top highlight + edge stroke
    highlight = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    hd = ImageDraw.Draw(highlight)
    hd.rounded_rectangle([8 * k, 8 * k, 248 * k, 128 * k], radius=radius, fill=(255, 255, 255, 10))
    canvas.paste(highlight, (0, 0), Image.composite(highlight.split()[3], Image.new("L", (S, S), 0), tile_mask))

    edge = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    ed = ImageDraw.Draw(edge)
    ed.rounded_rectangle([9 * k, 9 * k, 247 * k, 247 * k], radius=radius - k,
                         outline=EDGE_LIGHT + (150,), width=max(1, int(round(2 * k))))
    canvas = Image.alpha_composite(canvas, edge)

    # Connection arc + node dots (visible from 32 px up)
    if size >= 32:
        arc = Image.new("RGBA", (S, S), (0, 0, 0, 0))
        ad = ImageDraw.Draw(arc)
        cx, cy = 128 * k, 128 * k
        r = 104 * k
        # Draw the accent gradient by segment, using PIL arc from 150 to 330 degrees
        # (PIL angles: 0 = 3 o'clock, clockwise). This leaves the top-right open.
        steps = 36
        start_deg, end_deg = 145.0, 335.0
        arc_w = max(ss * 2, int(round(5 * k)))  # keep at least 2 px at final size
        for i in range(steps):
            a0 = start_deg + (end_deg - start_deg) * i / steps
            a1 = start_deg + (end_deg - start_deg) * (i + 1) / steps + 0.7
            t = (i + 0.5) / steps
            if t < 0.5:
                col = lerp_color(ACCENT_A, ACCENT_B, t / 0.5)
            else:
                col = lerp_color(ACCENT_B, ACCENT_C, (t - 0.5) / 0.5)
            ad.arc([cx - r, cy - r, cx + r, cy + r], start=a0, end=a1, fill=col + (190,), width=arc_w)
        # Rounded caps at both ends
        import math
        for deg, col, rad in ((start_deg, ACCENT_A, 6.5), (end_deg, ACCENT_C, 6.0)):
            ang = math.radians(deg)
            px = cx + r * math.cos(ang)
            py = cy + r * math.sin(ang)
            rr = max(ss * 1.4, rad * k * (0.85 if size < 32 else 1.0))
            ad.ellipse([px - rr, py - rr, px + rr, py + rr], fill=col + (220,))
        canvas = Image.alpha_composite(canvas, arc)

    # Layer panes at the top right (only from 48 px up)
    if size >= 48:
        panes = Image.new("RGBA", (S, S), (0, 0, 0, 0))
        grad = gradient_mask(S, [(0.0, (103, 232, 249)), (1.0, (129, 140, 248))], "diagonal")
        mask = Image.new("L", (S, S), 0)
        md = ImageDraw.Draw(mask)
        rects = [(156, 44, 0.95), (177, 44, 0.78), (156, 65, 0.78), (177, 65, 0.58)]
        for x, y, op in rects:
            box = [x * k, y * k, (x + 17) * k, (y + 17) * k]
            rr = 4.5 * k
            tmp = Image.new("L", (S, S), 0)
            ImageDraw.Draw(tmp).rounded_rectangle(box, radius=rr, fill=int(255 * op))
            mask = Image.composite(Image.new("L", (S, S), 255), mask, tmp) if False else mask
            mask.paste(Image.new("L", (S, S), int(255 * op)), (0, 0), tmp)
        panes.paste(grad, (0, 0), mask)
        canvas = Image.alpha_composite(canvas, panes)

    # Terminal prompt (chevron + underscore) in a cyan -> indigo -> purple gradient
    prompt_w = max(ss * 2, int(round(18 * k)))  # minimum 2 px stroke at final size
    if size <= 24:
        prompt_w = int(round(prompt_w * 1.25))
    prompt_mask = Image.new("L", (S, S), 0)
    pd = ImageDraw.Draw(prompt_mask)
    # Chevron as a thick polyline with round joins/caps
    pts = [(80 * k, 92 * k), (120 * k, 130 * k), (80 * k, 168 * k)]
    pd.line(pts, fill=255, width=prompt_w, joint="curve")
    for (px, py) in pts:
        r = prompt_w / 2.0
        pd.ellipse([px - r, py - r, px + r, py + r], fill=255)
    # Underscore
    p1 = (138 * k, 160 * k)
    p2 = (184 * k, 160 * k)
    pd.line([p1, p2], fill=255, width=prompt_w)
    for (px, py) in (p1, p2):
        r = prompt_w / 2.0
        pd.ellipse([px - r, py - r, px + r, py + r], fill=255)
    grad_prompt = gradient_mask(S, [(0.0, PROMPT_A), (0.55, PROMPT_B), (1.0, PROMPT_C)], "horizontal")
    prompt = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    prompt.paste(grad_prompt, (0, 0), prompt_mask)
    canvas = Image.alpha_composite(canvas, prompt)

    return canvas.resize((size, size), Image.LANCZOS)


def add_badge(base_img, badge_kind):
    """Add a status badge to a tray icon variant."""
    size = base_img.size[0]
    ss = 8
    S = size * ss
    img = base_img.resize((S, S), Image.LANCZOS)
    d = ImageDraw.Draw(img)
    k = S / 256.0
    # Badge position bottom-right
    cx, cy = 197 * k, 197 * k
    if size <= 20:
        r = 3.4 * ss
    elif size <= 24:
        r = 4.0 * ss
    elif size <= 32:
        r = 4.6 * ss
    else:
        r = 23 * k
    border = max(ss * 1.2, 7 * k)
    # Dark cutout ring so the badge reads clearly on any background
    d.ellipse([cx - r - border, cy - r - border, cx + r + border, cy + r + border], fill=(10, 16, 28, 255))
    if badge_kind == "running":
        grad = Image.fromarray(gradient_array(int(r * 2.4) + 4, (52, 211, 153), (16, 185, 129), "vertical"), "RGB").convert("RGBA")
        mask = Image.new("L", grad.size, 0)
        md = ImageDraw.Draw(mask)
        md.ellipse([1, 1, grad.size[0] - 2, grad.size[1] - 2], fill=255)
        ox = int(cx - r)
        oy = int(cy - r)
        img.paste(grad, (ox, oy), mask)
        # Small highlight dot
        hx, hy = cx - r * 0.32, cy - r * 0.32
        hr = max(ss * 0.7, r * 0.24)
        d.ellipse([hx - hr, hy - hr, hx + hr, hy + hr], fill=(236, 253, 245, 220))
    else:
        grad = Image.fromarray(gradient_array(int(r * 2.4) + 4, (148, 163, 184), (100, 116, 139), "vertical"), "RGB").convert("RGBA")
        mask = Image.new("L", grad.size, 0)
        ImageDraw.Draw(mask).ellipse([1, 1, grad.size[0] - 2, grad.size[1] - 2], fill=255)
        img.paste(grad, (int(cx - r), int(cy - r)), mask)
        # Dashed "paused" bar to indicate stopped
        bw = max(ss * 0.9, r * 0.26)
        bh = r * 0.72
        d.rounded_rectangle([cx - bw * 1.9, cy - bh / 2, cx - bw * 0.55, cy + bh / 2], radius=bw * 0.4, fill=(15, 23, 42, 210))
        d.rounded_rectangle([cx + bw * 0.55, cy - bh / 2, cx + bw * 1.9, cy + bh / 2], radius=bw * 0.4, fill=(15, 23, 42, 210))
    return img.resize((size, size), Image.LANCZOS)


def write_ico(path, images):
    """Write a multi-resolution ICO with 32-bit DIB entries and PNG for 256 px."""
    entries = []
    payloads = []
    for img in images:
        size = img.size[0]
        img = img.convert("RGBA")
        if size >= 256:
            buf = BytesIO()
            img.save(buf, format="PNG")
            data = buf.getvalue()
            entries.append((size, data, True))
            payloads.append(data)
        else:
            # BITMAPINFOHEADER (40 bytes) + BGRA bottom-up pixels + AND mask
            w = size
            h = size
            header = struct.pack(
                "<IIIHHIIIIII",
                40,          # biSize
                w,           # biWidth
                h * 2,       # biHeight (XOR + AND)
                1,           # biPlanes
                32,          # biBitCount
                0,           # biCompression = BI_RGB
                w * h * 4,   # biSizeImage
                0, 0, 0, 0,
            )
            arr = np.array(img, dtype=np.uint8)
            alpha = arr[:, :, 3]
            bgra = np.zeros((h, w, 4), dtype=np.uint8)
            bgra[:, :, 0] = arr[:, :, 2]
            bgra[:, :, 1] = arr[:, :, 1]
            bgra[:, :, 2] = arr[:, :, 0]
            bgra[:, :, 3] = alpha
            pixels = bgra[::-1].reshape(-1).tobytes()  # bottom-up
            # AND mask: 1 bit per pixel, rows padded to 32 bits; 1 = transparent
            row_bytes = ((w + 31) // 32) * 4
            mask = bytearray()
            for y in range(h - 1, -1, -1):
                row = bytearray(row_bytes)
                for x in range(w):
                    if alpha[y, x] == 0:
                        row[x // 8] |= (1 << (7 - (x % 8)))
                mask.extend(row)
            data = header + pixels + bytes(mask)
            entries.append((size, data, False))
            payloads.append(data)

    count = len(entries)
    offset = 6 + 16 * count
    out = bytearray()
    out.extend(struct.pack("<HHH", 0, 1, count))  # reserved, type=icon, count
    for (size, data, is_png) in entries:
        dim = 0 if size >= 256 else size
        out.extend(struct.pack(
            "<BBBBHHII",
            dim, dim, 0, 0, 1, 32,
            len(data), offset,
        ))
        offset += len(data)
    for data in payloads:
        out.extend(data)
    with open(path, "wb") as fh:
        fh.write(out)


def main():
    os.makedirs(ASSETS, exist_ok=True)
    app_sizes = [16, 20, 24, 32, 48, 64, 128, 256]
    app_imgs = [render_base(s) for s in app_sizes]
    write_ico(os.path.join(ASSETS, "app.ico"), app_imgs)
    app_imgs[-1].save(os.path.join(ASSETS, "icon-256.png"))

    tray_sizes = [16, 20, 24, 32, 48]
    base_tray = {s: render_base(s) for s in tray_sizes}
    run_imgs = [add_badge(base_tray[s], "running") for s in tray_sizes]
    stop_imgs = [add_badge(base_tray[s], "stopped") for s in tray_sizes]
    write_ico(os.path.join(ASSETS, "tray-running.ico"), run_imgs)
    write_ico(os.path.join(ASSETS, "tray-stopped.ico"), stop_imgs)

    # Contact sheet for visual review
    sheet = Image.new("RGBA", (1080, 660), (30, 34, 42, 255))
    d = ImageDraw.Draw(sheet)
    d.rectangle([540, 0, 1080, 660], fill=(236, 240, 245, 255))

    # Left: app sizes at zoom (16..48) and native sizes.
    x = 20
    for s in (16, 20, 24, 32, 48):
        im = render_base(s)
        z = 4 if s <= 24 else 2
        scaled = im.resize((s * z, s * z), Image.NEAREST)
        sheet.paste(scaled, (x, 20), scaled)
        x += s * z + 20
    x = 20
    for s in (16, 20, 24, 32, 48, 64):
        im = render_base(s)
        sheet.paste(im, (x, 240), im)
        x += max(s + 16, 50)
    big = render_base(256)
    sheet.paste(big, (20, 360), big)
    mid = render_base(128)
    sheet.paste(mid, (320, 360), mid)

    # Right: 128, then tray variants native and 3x zoom.
    sheet.paste(render_base(128), (560, 20))
    ty = 180
    for imgs in (run_imgs, stop_imgs):
        tx = 560
        for im in imgs:
            sheet.paste(im, (tx, ty), im)
            z = im.resize((im.size[0] * 3, im.size[1] * 3), Image.NEAREST)
            sheet.paste(z, (tx, ty + 56), z)
            tx += im.size[0] * 3 + 14
        ty += 220
    sheet.save(os.path.join(ASSETS, "icon-preview.png"))

    print("app.ico:", ", ".join(str(s) for s in app_sizes))
    print("tray-running.ico / tray-stopped.ico:", ", ".join(str(s) for s in tray_sizes))
    for name in ("app.ico", "tray-running.ico", "tray-stopped.ico", "icon-256.png", "icon-preview.png"):
        p = os.path.join(ASSETS, name)
        print(f"{name}: {os.path.getsize(p)} bytes")


if __name__ == "__main__":
    main()
