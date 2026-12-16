#!/usr/bin/env python3
# PPM -> PNG + contact sheet. usage: mock.py <dir>
import sys, os, glob
from PIL import Image, ImageDraw, ImageFont

d = sys.argv[1]
for p in glob.glob(os.path.join(d, "*.ppm")):
    Image.open(p).save(p[:-4] + ".png")
    os.remove(p)

def load(n): return Image.open(os.path.join(d, n + ".png")).convert("RGB")

font = ImageFont.load_default()
for f in ("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "C:/Windows/Fonts/arial.ttf"):
    if os.path.exists(f):
        font = ImageFont.truetype(f, 14)
        break

skins = sorted(os.path.basename(p)[:-len("_portrait.png")] for p in glob.glob(os.path.join(d, "?_*_portrait.png")))
pad, lab = 18, 24
W = pad + 360 + pad + 640 + pad + 360 + pad
H = pad + len(skins) * (lab + 640 + pad)
sheet = Image.new("RGB", (W, H), (38, 38, 42))
dr = ImageDraw.Draw(sheet)
y = pad
for base in skins:
    dr.text((pad, y), base.replace("_", " ") + "    portrait 360x640  |  landscape 640x360  |  1-bit-per-channel worst case",
            fill=(210, 210, 215), font=font)
    y += lab
    sheet.paste(load(base + "_portrait"), (pad, y))
    sheet.paste(load(base + "_landscape"), (pad + 360 + pad, y))
    sheet.paste(load(base + "_lowcolor"), (pad + 360 + pad + 640 + pad, y))
    y += 640 + pad
sheet.save(os.path.join(d, "contact_sheet.png"))
print("sheet", sheet.size)
