"""
Build the title-screen texture Art/TitleLogo.png from the wordmark artwork Art/TitleLogo_Source.png.

  - The wordmark, scaled to fit a 2048 x 1024 canvas (the title plane is 2:1).
  - A tagline under it, set in an engraved Roman titling face (Perpetua Titling, falling back to
    Castellar or Palatino), filled with a pearl-to-lavender gradient and flanked by small diamonds.
  - A soft dark shadow that hugs the artwork and fades out, so the wordmark reads against the
    lit gate behind it without any visible backing shape.

Run with the system Python (needs Pillow and numpy):  python Scripts/make_logo.py
Then re-run setup_assets.py to import it.
"""
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "Art", "TitleLogo_Source.png")
OUT = os.path.join(ROOT, "Art", "TitleLogo.png")
W, H = 2048, 1024
TAGLINE = ("WEIGH THE DEAD", "JUDGE YOURSELF")
FONTS = [r"C:\Windows\Fonts\PERTIBD.TTF", r"C:\Windows\Fonts\CASTELAR.TTF", r"C:\Windows\Fonts\palab.ttf"]


def font(size):
    for path in FONTS:
        if os.path.exists(path):
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()


def spaced_width(draw, text, f, tracking):
    return sum(draw.textlength(ch, font=f) for ch in text) + tracking * (len(text) - 1)


def draw_spaced(draw, x, y, text, f, tracking):
    for ch in text:
        draw.text((x, y), ch, font=f, fill=255)
        x += draw.textlength(ch, font=f) + tracking
    return x


def diamond(draw, cx, cy, r):
    draw.polygon([(cx, cy - r), (cx + r, cy), (cx, cy + r), (cx - r, cy)], fill=255)


def main():
    canvas = Image.new("RGBA", (W, H), (0, 0, 0, 0))

    # Wordmark across the upper part of the canvas, leaving room for the shadow at the edges.
    logo = Image.open(SRC).convert("RGBA")
    lw = 1880
    lh = round(logo.height * lw / logo.width)
    logo = logo.resize((lw, lh), Image.LANCZOS)
    top = 70
    canvas.alpha_composite(logo, ((W - lw) // 2, top))

    # Tagline mask: two phrases separated by a diamond, with short rules and diamonds at each end.
    mask = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(mask)
    f = font(66)
    tracking = 14
    gap = 90
    left_w = spaced_width(d, TAGLINE[0], f, tracking)
    right_w = spaced_width(d, TAGLINE[1], f, tracking)
    total = left_w + gap + right_w
    x0 = (W - total) / 2
    ty = top + lh + 34
    asc, desc = f.getmetrics()
    mid = ty + asc * 0.62
    draw_spaced(d, x0, ty, TAGLINE[0], f, tracking)
    diamond(d, x0 + left_w + gap / 2, mid, 13)
    draw_spaced(d, x0 + left_w + gap, ty, TAGLINE[1], f, tracking)
    for side in (-1, 1):
        edge = x0 - 40 if side < 0 else x0 + total + 40
        far = edge + side * 150
        d.line([(min(edge, far), mid), (max(edge, far), mid)], fill=255, width=4)
        diamond(d, far + side * 14, mid, 10)

    # Fill: pearl at the top of the letters fading to soft lavender at the base.
    ys = np.linspace(0.0, 1.0, H)[:, None]
    rel = np.clip((ys * H - ty) / (asc + desc), 0.0, 1.0)
    top_col = np.array([246, 240, 252], dtype=np.float32)
    bot_col = np.array([200, 178, 236], dtype=np.float32)
    rgb = top_col + (bot_col - top_col) * rel[..., None]
    rgb = np.broadcast_to(rgb, (H, W, 3)).astype(np.uint8)
    tag = Image.fromarray(np.dstack([rgb, np.array(mask)]), "RGBA")

    # A faint violet glow behind the tagline lifts it off the shadow.
    glow_a = mask.filter(ImageFilter.GaussianBlur(10)).point(lambda v: int(v * 0.55))
    glow = Image.new("RGBA", (W, H), (150, 90, 235, 0))
    glow.putalpha(glow_a)

    # Soft dark shadow hugging everything: grow the combined silhouette, then blur it out.
    sil = Image.fromarray(np.maximum(np.array(canvas)[..., 3], np.array(mask)))
    shadow_a = sil.filter(ImageFilter.MaxFilter(31)).filter(ImageFilter.GaussianBlur(34))
    shadow_a = shadow_a.point(lambda v: min(255, int(v * 1.35)))
    shadow = Image.new("RGBA", (W, H), (8, 3, 16, 0))
    shadow.putalpha(shadow_a)

    out = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    out.alpha_composite(shadow)
    out.alpha_composite(glow)
    out.alpha_composite(canvas)
    out.alpha_composite(tag)
    out.save(OUT)
    print("wrote", OUT)


if __name__ == "__main__":
    main()
