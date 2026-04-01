#!/usr/bin/env python3
"""Generate MonoRealm.icns app icon.

Retro pixel-art style: a floating island realm with greenery, water,
and a tiny dungeon entrance — evoking "MonoRealm".

Usage:
    conda activate mango
    python tools/gen_app_icon.py
    # Output: platform/macos/MonoRealm.icns
"""

import os
import random
import subprocess
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
OUT_ICNS = ROOT / "platform" / "macos" / "MonoRealm.icns"

# Pixel grid: we draw on a 32x32 grid then scale up.
GRID = 32


def render_pixel_grid() -> list[list[tuple[int, int, int, int]]]:
    """Return a 32x32 RGBA pixel grid."""
    T = (0, 0, 0, 0)  # transparent

    # Palette — retro earthy tones
    SKY_TOP    = (25, 20, 50, 255)
    SKY_BOT    = (40, 35, 70, 255)
    WATER_DARK = (30, 60, 120, 255)
    WATER_MID  = (40, 80, 150, 255)
    WATER_LIT  = (60, 110, 180, 255)
    DIRT_DARK  = (90, 60, 30, 255)
    DIRT       = (120, 80, 40, 255)
    DIRT_LITE  = (140, 100, 55, 255)
    GRASS_DARK = (30, 100, 30, 255)
    GRASS      = (50, 140, 50, 255)
    GRASS_LIT  = (80, 170, 60, 255)
    TREE_TRUNK = (80, 55, 30, 255)
    TREE_LEAF  = (35, 110, 40, 255)
    TREE_LIT   = (60, 145, 55, 255)
    STONE_DARK = (60, 60, 65, 255)
    STONE      = (90, 90, 95, 255)
    STONE_LIT  = (110, 110, 115, 255)
    DOOR       = (50, 35, 20, 255)
    STAR       = (220, 220, 180, 200)
    AT_YELLOW  = (255, 255, 85, 255)

    grid = [[T] * GRID for _ in range(GRID)]

    def put(x, y, c):
        if 0 <= x < GRID and 0 <= y < GRID:
            grid[y][x] = c

    # --- Sky gradient ---
    for y in range(GRID):
        t = y / (GRID - 1)
        r = int(SKY_TOP[0] * (1 - t) + SKY_BOT[0] * t)
        g = int(SKY_TOP[1] * (1 - t) + SKY_BOT[1] * t)
        b = int(SKY_TOP[2] * (1 - t) + SKY_BOT[2] * t)
        for x in range(GRID):
            put(x, y, (r, g, b, 255))

    # --- Stars ---
    rng = random.Random(7)
    for _ in range(12):
        sx, sy = rng.randint(1, 30), rng.randint(1, 10)
        put(sx, sy, STAR)

    # --- Water at bottom ---
    for y in range(24, GRID):
        for x in range(GRID):
            wave = rng.choice([WATER_DARK, WATER_MID, WATER_LIT])
            put(x, y, wave)

    # --- Floating island shape (ellipse-ish, rows 14-26) ---
    island_rows = {
        13: (11, 20),
        14: (9, 22),
        15: (8, 24),
        16: (7, 25),
        17: (6, 26),
        18: (6, 26),
        19: (7, 25),
        20: (8, 24),
        21: (9, 23),
        22: (10, 22),
        23: (12, 20),
    }

    # Dirt body
    for y, (x0, x1) in island_rows.items():
        for x in range(x0, x1):
            if y <= 15:
                put(x, y, GRASS if rng.random() > 0.3 else GRASS_LIT)
            elif y <= 17:
                put(x, y, DIRT if rng.random() > 0.4 else DIRT_LITE)
            else:
                put(x, y, DIRT_DARK if rng.random() > 0.5 else DIRT)

    # --- Grass surface (rows 13-15) ---
    grass_rows = {
        12: (12, 19),
        13: (10, 21),
    }
    for y, (x0, x1) in grass_rows.items():
        for x in range(x0, x1):
            c = rng.choice([GRASS, GRASS_LIT, GRASS_DARK])
            put(x, y, c)

    # --- Trees ---
    trees = [(11, 11), (14, 10), (19, 11), (17, 10)]
    for tx, ty in trees:
        # trunk
        put(tx, ty + 1, TREE_TRUNK)
        put(tx, ty + 2, TREE_TRUNK)
        # canopy
        for dx in range(-1, 2):
            put(tx + dx, ty, TREE_LEAF)
            put(tx + dx, ty - 1, rng.choice([TREE_LEAF, TREE_LIT]))
        put(tx, ty - 2, TREE_LIT)

    # --- Stone dungeon entrance (right side of island) ---
    dx_base = 21
    dy_base = 14
    # Stone frame
    for dy in range(0, 4):
        put(dx_base, dy_base + dy, STONE)
        put(dx_base + 3, dy_base + dy, STONE)
    for ddx in range(0, 4):
        put(dx_base + ddx, dy_base, STONE_LIT)
    # Dark doorway
    put(dx_base + 1, dy_base + 1, DOOR)
    put(dx_base + 2, dy_base + 1, DOOR)
    put(dx_base + 1, dy_base + 2, DOOR)
    put(dx_base + 2, dy_base + 2, DOOR)
    put(dx_base + 1, dy_base + 3, DOOR)
    put(dx_base + 2, dy_base + 3, DOOR)

    # --- '@' player near dungeon entrance ---
    put(dx_base - 1, dy_base + 2, AT_YELLOW)

    return grid


def grid_to_image(grid: list[list[tuple]], size: int) -> Image.Image:
    """Scale pixel grid to target size with nearest-neighbor."""
    img = Image.new("RGBA", (GRID, GRID))
    for y in range(GRID):
        for x in range(GRID):
            img.putpixel((x, y), grid[y][x])

    # Round corners on the scaled image
    scaled = img.resize((size, size), Image.NEAREST)

    # Apply rounded corner mask
    mask = Image.new("L", (size, size), 0)
    draw = ImageDraw.Draw(mask)
    radius = size // 5
    draw.rounded_rectangle([0, 0, size - 1, size - 1], radius=radius, fill=255)
    scaled.putalpha(mask)

    return scaled


def main():
    grid = render_pixel_grid()
    sizes = [16, 32, 64, 128, 256, 512, 1024]

    with tempfile.TemporaryDirectory() as tmpdir:
        iconset = Path(tmpdir) / "MonoRealm.iconset"
        iconset.mkdir()

        for sz in sizes:
            img = grid_to_image(grid, sz)
            if sz <= 512:
                img.save(iconset / f"icon_{sz}x{sz}.png")
            if sz >= 32:
                half = sz // 2
                img.save(iconset / f"icon_{half}x{half}@2x.png")

        OUT_ICNS.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(
            ["iconutil", "-c", "icns", str(iconset), "-o", str(OUT_ICNS)],
            check=True,
        )
        print(f"Created: {OUT_ICNS}")

        # Also save a preview
        preview = grid_to_image(grid, 256)
        preview.save("/tmp/monorealm_icon_preview.png")
        print("Preview: /tmp/monorealm_icon_preview.png")


if __name__ == "__main__":
    main()
