#!/usr/bin/env python3
"""Generate the GTA VI MENA app icon (dark navy / mint) as src/icon.ico."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
OUT_ICO = ROOT / "src" / "icon.ico"
OUT_PNG = ROOT / "docs" / "icon.png"
S = 1024

NAVY_TOP = (4, 8, 15)       # #04080F
NAVY_BOTTOM = (14, 27, 44)  # #0E1B2C
MINT = (168, 230, 184)      # #A8E6B8
MINT_DIM = (46, 92, 70)

img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
px = img.load()
for y in range(S):
    t = y / (S - 1)
    r = round(NAVY_TOP[0] + (NAVY_BOTTOM[0] - NAVY_TOP[0]) * t)
    g = round(NAVY_TOP[1] + (NAVY_BOTTOM[1] - NAVY_TOP[1]) * t)
    b = round(NAVY_TOP[2] + (NAVY_BOTTOM[2] - NAVY_TOP[2]) * t)
    for x in range(S):
        px[x, y] = (r, g, b, 255)

# Rounded-corner mask + mint border
mask = Image.new("L", (S, S), 0)
ImageDraw.Draw(mask).rounded_rectangle([0, 0, S - 1, S - 1], radius=180, fill=255)
img.putalpha(mask)
d = ImageDraw.Draw(img)
d.rounded_rectangle([18, 18, S - 19, S - 19], radius=164, outline=MINT_DIM + (255,), width=10)

font_path = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
font = ImageFont.truetype(font_path, 430)
d.text((S / 2, S / 2 + 8), "VI", font=font, fill=MINT + (255,), anchor="mm")

OUT_PNG.parent.mkdir(parents=True, exist_ok=True)
img.resize((256, 256), Image.LANCZOS).save(OUT_PNG)
img.save(OUT_ICO, format="ICO",
         sizes=[(16, 16), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
print(f"Wrote {OUT_ICO} and {OUT_PNG}")
