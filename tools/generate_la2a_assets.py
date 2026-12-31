import os
import math
from PIL import Image, ImageDraw, ImageFilter

os.makedirs("Assets", exist_ok=True)

def make_chassis(w=860, h=380):
    img = Image.new("RGBA", (w, h), (185, 188, 192, 255))
    px = img.load()
    for y in range(h):
        for x in range(w):
            grain = int(6 * math.sin(x * 0.03 + (y % 5) * 1.7) + 4 * math.cos(y * 0.9))
            r = max(145, min(215, 188 + grain))
            g = max(148, min(218, 191 + grain))
            b = max(152, min(222, 195 + grain))
            px[x, y] = (r, g, b, 255)

    draw = ImageDraw.Draw(img)
    # Biseles del chasis
    draw.rectangle([0, 0, w-1, h-1], outline=(70, 72, 76, 255), width=4)
    draw.rectangle([14, 14, w-15, h-15], outline=(110, 114, 118, 255), width=2)
    # Panel superior oscuro tipo placa clásica
    draw.rectangle([28, 26, w-29, 78], fill=(32, 34, 38, 255), outline=(90, 94, 98, 255), width=2)
    img.save("Assets/chassis.png")

def make_screw(size=28):
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    c = size // 2
    draw.ellipse([2, 2, size-3, size-3], fill=(150, 154, 160, 255), outline=(55, 58, 62, 255), width=2)
    draw.line([6, 6, size-7, size-7], fill=(45, 48, 52, 255), width=3)
    draw.line([size-7, 6, 6, size-7], fill=(45, 48, 52, 255), width=3)
    img.save("Assets/screw.png")

def make_vu_panel(w=280, h=175):
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    # Marco metálico del VU
    draw.rounded_rectangle([0, 0, w-1, h-1], radius=12, fill=(38, 40, 44, 255), outline=(95, 98, 102, 255), width=3)
    # Fondo cálido iluminado
    draw.rounded_rectangle([12, 12, w-13, h-13], radius=8, fill=(246, 224, 178, 255))
    # Arco escala dB
    cx, cy = w // 2, h + 18
    r = 148
    draw.arc([cx-r, cy-r, cx+r, cy+r], start=220, end=320, fill=(40, 32, 24, 255), width=3)
    draw.arc([cx-r, cy-r, cx+r, cy+r], start=285, end=320, fill=(195, 42, 35, 255), width=4)
    # Marcas de reducción de ganancia (-20 a 0 dB)
    for i in range(11):
        ang = math.radians(220 + i * 10)
        x1, y1 = cx + math.cos(ang)*(r-10), cy + math.sin(ang)*(r-10)
        x2, y2 = cx + math.cos(ang)*(r+4), cy + math.sin(ang)*(r+4)
        col = (195, 42, 35, 255) if i >= 7 else (35, 30, 26, 255)
        draw.line([x1, y1, x2, y2], fill=col, width=2)
    img.save("Assets/vu_bg.png")

def make_vu_glass(w=280, h=175):
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    # Reflejo diagonal sutil en cristal
    draw.polygon([(18, 16), (170, 16), (95, 110), (18, 110)], fill=(255, 255, 255, 38))
    draw.rounded_rectangle([12, 12, w-13, h-13], radius=8, outline=(255, 255, 255, 55), width=2)
    img.save("Assets/vu_glass.png")

def make_knob_filmstrip(filename, size=110, frames=65, accent=(220, 220, 220)):
    strip = Image.new("RGBA", (size, size * frames), (0, 0, 0, 0))
    for i in range(frames):
        frame = Image.new("RGBA", (size, size), (0, 0, 0, 0))
        # Sombra proyectada 3D
        shadow = Image.new("RGBA", (size, size), (0, 0, 0, 0))
        sdraw = ImageDraw.Draw(shadow)
        sdraw.ellipse([14, 18, size-8, size-4], fill=(0, 0, 0, 130))
        shadow = shadow.filter(ImageFilter.GaussianBlur(5))
        frame = Image.alpha_composite(frame, shadow)

        draw = ImageDraw.Draw(frame)
        c = size // 2
        r = size // 2 - 12
        # Cuerpo baquelita negra 3D
        draw.ellipse([c-r, c-r, c+r, c+r], fill=(28, 30, 34, 255), outline=(75, 78, 84, 255), width=2)
        draw.ellipse([c-r+7, c-r+7, c+r-7, c+r-7], fill=(42, 45, 50, 255), outline=(18, 19, 22, 255), width=2)

        # Indicador rotado (-135° a +135°)
        norm = i / (frames - 1)
        angle = math.radians(-225 + norm * 270)
        x1 = c + math.cos(angle) * (r * 0.28)
        y1 = c + math.sin(angle) * (r * 0.28)
        x2 = c + math.cos(angle) * (r * 0.85)
        y2 = c + math.sin(angle) * (r * 0.85)
        draw.line([x1, y1, x2, y2], fill=accent + (255,), width=4)

        strip.paste(frame, (0, i * size))
    strip.save(f"Assets/{filename}")

if __name__ == "__main__":
    make_chassis()
    make_screw()
    make_vu_panel()
    make_vu_glass()
    make_knob_filmstrip("knob_big.png", size=120, frames=65, accent=(245, 245, 245))
    make_knob_filmstrip("knob_small.png", size=76, frames=65, accent=(235, 185, 95))
    print("Assets 3D generados correctamente.")
