import os
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

os.makedirs("Assets", exist_ok=True)
rng = np.random.default_rng(42)

def load_font(size, bold=True):
    paths = [
        "C:/Windows/Fonts/segoeuib.ttf" if bold else "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arialbd.ttf" if bold else "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/tahomabd.ttf" if bold else "C:/Windows/Fonts/tahoma.ttf",
    ]
    for p in paths:
        if os.path.exists(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()

def make_chassis(w=920, h=410):
    y_idx, x_idx = np.mgrid[0:h, 0:w].astype(np.float32)

    # Aluminio cepillado horizontal de alta densidad
    fine_grain = rng.normal(0, 6.0, (h, 1)) + rng.normal(0, 1.8, (h, w))
    kernel = np.ones(24, dtype=np.float32) / 24.0
    brushed = np.apply_along_axis(lambda m: np.convolve(m, kernel, mode="same"), axis=1, arr=fine_grain)

    # Luz de estudio desde arriba-izquierda + sombreado en bordes
    vignette = 1.06 - 0.16 * (((x_idx / w) - 0.38) ** 2 + ((y_idx / h) - 0.28) ** 2)
    lum = np.clip((178.0 + brushed) * vignette, 118, 224)

    rgb = np.stack([lum * 0.99, lum * 1.00, lum * 1.02], axis=-1).astype(np.uint8)
    alpha = np.full((h, w, 1), 255, dtype=np.uint8)
    img = Image.fromarray(np.concatenate([rgb, alpha], axis=-1), "RGBA")
    draw = ImageDraw.Draw(img)

    # Orejas de rack laterales en acero oscuro
    rack_w = 34
    draw.rectangle([0, 0, rack_w, h], fill=(30, 32, 36, 255))
    draw.rectangle([w - rack_w, 0, w, h], fill=(30, 32, 36, 255))

    # Biseles metálicos verticales de unión
    draw.line([rack_w, 0, rack_w, h], fill=(60, 63, 68, 255), width=2)
    draw.line([rack_w + 2, 0, rack_w + 2, h], fill=(235, 238, 242, 255), width=1)
    draw.line([w - rack_w - 1, 0, w - rack_w - 1, h], fill=(225, 228, 232, 255), width=1)
    draw.line([w - rack_w, 0, w - rack_w, h], fill=(45, 48, 52, 255), width=2)

    # Ranuras de tornillos de rack
    for sy in [54, h - 54]:
        for sx in [17, w - 17]:
            draw.rounded_rectangle([sx - 9, sy - 6, sx + 9, sy + 6], radius=5,
                                   fill=(12, 13, 15, 255), outline=(78, 82, 88, 255), width=1)

    # Biseles superior e inferior del panel frontal
    draw.line([rack_w, 1, w - rack_w, 1], fill=(238, 240, 245, 255), width=2)
    draw.line([rack_w, h - 2, w - rack_w, h - 2], fill=(58, 60, 65, 255), width=2)

    # Placa superior negra anodizada hundida con bisel cromado
    px1, py1, px2, py2 = 58, 22, w - 58, 76
    draw.rounded_rectangle([px1 - 2, py1 - 2, px2 + 2, py2 + 2], radius=5, fill=(72, 75, 82, 255))
    draw.rounded_rectangle([px1, py1, px2, py2], radius=4, fill=(22, 24, 28, 255))
    draw.line([px1 + 2, py2 + 1, px2 - 2, py2 + 1], fill=(230, 233, 238, 255), width=1)

    f_brand = load_font(15, bold=True)
    f_model = load_font(23, bold=True)
    f_sub   = load_font(13, bold=False)
    draw.text((px1 + 22, py1 + 16), "TELETRONIX", fill=(218, 178, 98, 255), font=f_brand)
    draw.text((px1 + 148, py1 + 11), "MODEL LA-2A", fill=(244, 240, 230, 255), font=f_model)
    draw.text((px1 + 332, py1 + 18), "LEVELING AMPLIFIER", fill=(192, 196, 202, 255), font=f_sub)

    # Escalas radiales grabadas y placas identificativas
    f_tick = load_font(11, bold=True)
    f_lbl  = load_font(12, bold=True)

    def draw_dial_scale(cx, cy, radius, label, big=True):
        steps = 11
        for i in range(steps):
            norm = i / (steps - 1)
            ang = math.radians(-225 + norm * 270)
            r1 = radius + 6
            r2 = radius + (14 if i % 2 == 0 else 10)
            x1, y1 = cx + math.cos(ang) * r1, cy + math.sin(ang) * r1
            x2, y2 = cx + math.cos(ang) * r2, cy + math.sin(ang) * r2
            draw.line([x1, y1, x2, y2], fill=(32, 34, 38, 240), width=2 if i % 2 == 0 else 1)
            if big and i % 2 == 0:
                rt = radius + 25
                tx, ty = cx + math.cos(ang) * rt, cy + math.sin(ang) * rt
                txt = str(i * 10)
                bbox = draw.textbbox((0, 0), txt, font=f_tick)
                tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
                draw.text((tx - tw / 2, ty - th / 2), txt, fill=(28, 30, 34, 245), font=f_tick)

        lw = 148 if big else 106
        lh = 22
        lx, ly = int(cx - lw / 2), int(cy + radius + (30 if big else 18))
        draw.rounded_rectangle([lx - 1, ly - 1, lx + lw + 1, ly + lh + 1], radius=4, fill=(230, 233, 238, 180))
        draw.rounded_rectangle([lx, ly, lx + lw, ly + lh], radius=3, fill=(26, 28, 32, 255), outline=(85, 88, 94, 255), width=1)
        bbox = draw.textbbox((0, 0), label, font=f_lbl)
        tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
        draw.text((cx - tw / 2, ly + (lh - th) / 2 - 1), label, fill=(242, 238, 228, 255), font=f_lbl)

    draw_dial_scale(175, 175, 56, "GAIN", big=True)
    draw_dial_scale(745, 175, 56, "PEAK REDUCTION", big=True)
    draw_dial_scale(175, 322, 34, "EMPHASIS", big=False)
    draw_dial_scale(460, 332, 34, "WARMTH", big=False)
    draw_dial_scale(745, 322, 34, "MIX", big=False)

    img.save("Assets/chassis.png")

def make_screw(size=26):
    y, x = np.mgrid[0:size, 0:size].astype(np.float32)
    c = (size - 1) / 2.0
    dx, dy = x - c, y - c
    dist = np.sqrt(dx * dx + dy * dy)
    r = size * 0.42

    arr = np.zeros((size, size, 4), dtype=np.uint8)
    mask = dist <= r
    nx = np.clip(dx / r, -1, 1)
    ny = np.clip(dy / r, -1, 1)
    nz = np.sqrt(np.maximum(0.0, 1.0 - nx * nx - ny * ny))
    shade = np.clip(0.32 + 0.68 * (-0.55 * nx - 0.65 * ny + 0.52 * nz), 0.15, 1.0)

    val = (shade * 230).astype(np.uint8)
    arr[mask, 0] = val[mask]
    arr[mask, 1] = val[mask]
    arr[mask, 2] = np.clip(val[mask] * 1.03, 0, 255).astype(np.uint8)
    arr[mask, 3] = 255

    img = Image.fromarray(arr, "RGBA")
    draw = ImageDraw.Draw(img)
    draw.ellipse([c - r, c - r, c + r, c + r], outline=(40, 42, 46, 255), width=1)
    draw.line([c - 5, c - 5, c + 5, c + 5], fill=(28, 30, 34, 255), width=2)
    draw.line([c + 5, c - 5, c - 5, c + 5], fill=(28, 30, 34, 255), width=2)
    img.save("Assets/screw.png")

def make_vu_panel(w=330, h=196):
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    # Marco metálico biselado profundo
    draw.rounded_rectangle([2, 4, w - 1, h - 1], radius=14, fill=(14, 15, 18, 220))
    draw.rounded_rectangle([0, 0, w - 3, h - 3], radius=13, fill=(34, 36, 40, 255), outline=(145, 148, 155, 255), width=2)
    draw.rounded_rectangle([8, 8, w - 11, h - 11], radius=9, fill=(20, 18, 16, 255))

    # Carátula retroiluminada cálida tipo bombilla incandescente
    iw, ih = w - 26, h - 26
    yy, xx = np.mgrid[0:ih, 0:iw].astype(np.float32)
    cx_g, cy_g = iw * 0.5, ih * 0.58
    d2 = ((xx - cx_g) / (iw * 0.62)) ** 2 + ((yy - cy_g) / (ih * 0.72)) ** 2
    glow = np.clip(1.08 - 0.36 * d2, 0.62, 1.06)

    r_ch = np.clip(254 * glow, 0, 255).astype(np.uint8)
    g_ch = np.clip(216 * glow, 0, 255).astype(np.uint8)
    b_ch = np.clip(148 * glow, 0, 255).astype(np.uint8)
    a_ch = np.full((ih, iw), 255, dtype=np.uint8)
    face = Image.fromarray(np.stack([r_ch, g_ch, b_ch, a_ch], axis=-1), "RGBA")

    mask = Image.new("L", (iw, ih), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, iw - 1, ih - 1], radius=7, fill=255)
    img.paste(face, (13, 13), mask)

    cx, cy = w // 2, h + 28
    r_arc = 166
    draw.arc([cx - r_arc, cy - r_arc, cx + r_arc, cy + r_arc], start=224, end=292, fill=(36, 28, 20, 255), width=3)
    draw.arc([cx - r_arc, cy - r_arc, cx + r_arc, cy + r_arc], start=292, end=316, fill=(198, 34, 26, 255), width=4)

    f_vu = load_font(11, bold=True)
    f_vu_big = load_font(16, bold=True)
    marks = [
        (224, "-20"), (235, "-10"), (247, "-7"), (260, "-5"),
        (274, "-3"), (286, "-1"), (292, "0"), (304, "+1"), (316, "+3")
    ]
    for deg, lbl in marks:
        ang = math.radians(deg)
        is_red = deg >= 292
        col = (198, 34, 26, 255) if is_red else (36, 28, 20, 255)
        x1, y1 = cx + math.cos(ang) * (r_arc - 10), cy + math.sin(ang) * (r_arc - 10)
        x2, y2 = cx + math.cos(ang) * (r_arc + 5), cy + math.sin(ang) * (r_arc + 5)
        draw.line([x1, y1, x2, y2], fill=col, width=2)

        xt, yt = cx + math.cos(ang) * (r_arc + 16), cy + math.sin(ang) * (r_arc + 16)
        bbox = draw.textbbox((0, 0), lbl, font=f_vu)
        draw.text((xt - (bbox[2] - bbox[0]) / 2, yt - (bbox[3] - bbox[1]) / 2), lbl, fill=col, font=f_vu)

    for deg in range(224, 317, 4):
        ang = math.radians(deg)
        col = (198, 34, 26, 200) if deg >= 292 else (36, 28, 20, 180)
        x1, y1 = cx + math.cos(ang) * (r_arc - 5), cy + math.sin(ang) * (r_arc - 5)
        x2, y2 = cx + math.cos(ang) * r_arc, cy + math.sin(ang) * r_arc
        draw.line([x1, y1, x2, y2], fill=col, width=1)

    draw.text((w // 2 - 13, 86), "VU", fill=(40, 32, 22, 240), font=f_vu_big)
    draw.text((w // 2 - 52, 108), "GAIN REDUCTION", fill=(68, 54, 38, 215), font=load_font(10, bold=True))
    draw.ellipse([cx - 24, h - 28, cx + 24, h + 16], fill=(26, 26, 28, 255))
    img.save("Assets/vu_bg.png")

def make_vu_glass(w=330, h=196):
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    draw.rounded_rectangle([13, 13, w - 14, h - 14], radius=7, outline=(0, 0, 0, 120), width=4)
    draw.polygon([(16, 15), (210, 15), (115, 125), (16, 125)], fill=(255, 255, 255, 28))
    draw.line([(16, 16), (w - 17, 16)], fill=(255, 255, 255, 75), width=1)
    img.save("Assets/vu_glass.png")

def make_knob_filmstrip(filename, size=128, frames=65, pointer_color=(248, 245, 236)):
    strip = Image.new("RGBA", (size, size * frames), (0, 0, 0, 0))
    y, x = np.mgrid[0:size, 0:size].astype(np.float32)
    c = (size - 1) / 2.0
    dx, dy = x - c, y - c
    dist = np.sqrt(dx * dx + dy * dy)
    theta = np.arctan2(dy, dx)

    r_outer = size * 0.40
    r_inner = size * 0.27

shadow = Image.new("RGBA", (size, size), (0, 0, 0, 0))
ImageDraw.Draw(shadow).ellipse(
[c - r_outer + 5, c - r_outer + 8, c + r_outer + 8, c + r_outer + 11],
fill=(0, 0, 0, 165)
)
shadow = shadow.filter(ImageFilter.GaussianBlur(5))
light_dir = np.clip(0.45 - 0.45 * (dx / r_outer) - 0.55 * (dy / r_outer), 0.15, 1.0)
bevel = np.clip((r_outer - dist) / (r_outer - r_inner), 0.0, 1.0)
body_mask = (dist <= r_outer) & (dist > r_inner)
cap_mask = dist <= r_inner
aniso = 0.85 + 0.15 * np.cos(2.0 * (theta - 0.6))
cap_shade = np.clip((188 * aniso) * (0.75 + 0.35 * light_dir), 112, 238)
for i in range(frames):
norm = i / (frames - 1)
rot = math.radians(-225 + norm * 270)
arr = np.zeros((size, size, 4), dtype=np.uint8)
flutes = 0.5 + 0.5 * np.cos(24.0 * (theta - rot))
bakelite = np.clip((26 + 26 * flutes + 22 * bevel) * light_dir, 12, 90)
arr[body_mask, 0] = bakelite[body_mask].astype(np.uint8)
arr[body_mask, 1] = bakelite[body_mask].astype(np.uint8)
arr[body_mask, 2] = np.clip(bakelite[body_mask] * 1.04, 0, 255).astype(np.uint8)
arr[body_mask, 3] = 255
arr[cap_mask, 0] = cap_shade[cap_mask].astype(np.uint8)
arr[cap_mask, 1] = cap_shade[cap_mask].astype(np.uint8)
arr[cap_mask, 2] = np.clip(cap_shade[cap_mask] * 1.02, 0, 255).astype(np.uint8)
arr[cap_mask, 3] = 255
knob_img = Image.fromarray(arr, "RGBA")
draw = ImageDraw.Draw(knob_img)
draw.ellipse([c - r_inner, c - r_inner, c + r_inner, c + r_inner], outline=(55, 58, 62, 255), width=2)
draw.ellipse([c - r_outer, c - r_outer, c + r_outer, c + r_outer], outline=(20, 22, 25, 255), width=1)
x1 = c + math.cos(rot) * (r_inner * 0.22)
y1 = c + math.sin(rot) * (r_inner * 0.22)
x2 = c + math.cos(rot) * (r_outer * 0.94)
y2 = c + math.sin(rot) * (r_outer * 0.94)
draw.line([x1, y1, x2, y2], fill=(20, 22, 25, 255), width=5)
draw.line([x1, y1, x2, y2], fill=pointer_color + (255,), width=3)
composed = Image.alpha_composite(shadow, knob_img)
strip.paste(composed, (0, i * size))
strip.save(f"Assets/{filename}")
if name == "main":
make_chassis()
make_screw()
make_vu_panel()
make_vu_glass()
make_knob_filmstrip("knob_big.png", size=128, frames=65, pointer_color=(248, 245, 236))
make_knob_filmstrip("knob_small.png", size=82, frames=65, pointer_color=(245, 195, 95))
print("Assets 3D estilo UAD generados.")
