import os
import struct
import random
import math

# إنشاء المجلدات المطلوبة تلقائياً
os.makedirs("assets", exist_ok=True)
os.makedirs("assets/LaunchPlatform", exist_ok=True)

def save_bmp(filename, width, height, pixel_fn):
    """حفظ صورة 24-bit BMP غير مضغوطة متوافقة مع TextureManager"""
    row_size = (width * 3 + 3) & ~3
    image_size = row_size * height
    file_size = 54 + image_size

    header = struct.pack("<2sIHHI", b"BM", file_size, 0, 0, 54)
    info = struct.pack("<IIIHHIIIIII", 40, width, height, 1, 24, 0, image_size, 2835, 2835, 0, 0)

    data = bytearray()
    for y in range(height):
        row = bytearray()
        for x in range(width):
            r, g, b = pixel_fn(x, y, width, height)
            row.extend((max(0, min(255, int(b))),
                        max(0, min(255, int(g))),
                        max(0, min(255, int(r)))))
        row.extend(b"\x00" * (row_size - width * 3))
        data.extend(row)

    with open(filename, "wb") as f:
        f.write(header + info + data)
    print(f"Created: {filename}")

# --- 1. خامات البيئة العامة (assets/) ---
def sand_pixel(x, y, w, h):
    noise = random.randint(-12, 12)
    wave = int(10 * math.sin(x * 0.08 + math.sin(y * 0.04) * 2.0))
    return (195 + wave + noise, 175 + wave + noise, 125 + wave + noise)

def rock_pixel(x, y, w, h):
    noise = random.randint(-20, 20)
    patch = int(18 * math.sin(x * 0.05) * math.cos(y * 0.05))
    base = 95 + patch + noise
    return (base, base + 4, base + 8)

def water_sky_pixel(x, y, w, h):
    t = y / float(h)
    ripple = int(8 * math.sin(x * 0.1 + y * 0.15))
    r = 10 + int(35 * t) + ripple
    g = 55 + int(85 * t) + ripple
    b = 95 + int(95 * t) + ripple
    return (r, g, b)

# --- 2. خامات منصة الإطلاق (assets/LaunchPlatform/) ---
def metal_pixel(x, y, w, h):
    noise = random.randint(-8, 8)
    base = 128 + noise
    if x % 64 < 2 or y % 64 < 2:
        base -= 35
    elif (x % 64 in (6, 58)) and (y % 64 in (6, 58)):
        base -= 25
    return (base - 6, base, base + 8)

def hazard_pixel(x, y, w, h):
    if ((x + y) // 32) % 2 == 0:
        return (230, 180, 20)
    return (30, 30, 34)

def rocket_pixel(x, y, w, h):
    noise = random.randint(-4, 4)
    if y % 64 < 2 or x % 128 < 2:
        return (180 + noise, 185 + noise, 190 + noise)
    return (235 + noise, 238 + noise, 242 + noise)

def crate_pixel(x, y, w, h):
    noise = random.randint(-10, 10)
    if x < 16 or x >= w - 16 or y < 16 or y >= h - 16:
        return (110 + noise, 115 + noise, 120 + noise)
    if y % 32 < 3:
        return (75 + noise, 80 + noise, 85 + noise)
    return (145 + noise, 130 + noise, 110 + noise)

# توليد صور البيئة
save_bmp("assets/sand.bmp", 256, 256, sand_pixel)
save_bmp("assets/rock.bmp", 256, 256, rock_pixel)
save_bmp("assets/water_sky.bmp", 256, 256, water_sky_pixel)

# توليد صور منصة الإطلاق
save_bmp("assets/LaunchPlatform/launch_metal.bmp", 256, 256, metal_pixel)
save_bmp("assets/LaunchPlatform/launch_hazard.bmp", 256, 256, hazard_pixel)
save_bmp("assets/LaunchPlatform/launch_rocket.bmp", 256, 256, rocket_pixel)
save_bmp("assets/LaunchPlatform/launch_crate.bmp", 256, 256, crate_pixel)