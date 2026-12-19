#!/usr/bin/env python3
"""Render a PC-side preview of the CyberAquarium sketch.

This is a visual approximation of the firmware's 128x64 framebuffer, using the
same Adafruit 5x7 font, layout, icon and state timing.  It is not an emulator:
it exists so the look can be checked without flashing hardware.
"""

from __future__ import annotations

import math
import re
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
FONT_C = (
    ROOT
    / "tools"
    / "arduino-user"
    / "libraries"
    / "Adafruit_GFX_Library"
    / "src"
    / "glcdfont.c"
)
OUT = ROOT / "preview"

W, H = 128, 64
SS = 4  # preview scale

STATE_NAMES = ["IDLE", "THINK", "WAIT", "DONE", "ERROR"]
STATE_LABELS = ["", "thinking...", "hey?hey?", "done!", "oops!!!"]
DEMO_MS = [9000, 9000, 6500, 6500, 4500]
SPINNER = "|/-\\"
CHECK = [0x00, 0x01, 0x03, 0x06, 0x8C, 0xD8, 0x70, 0x20]


def load_font() -> list[list[int]]:
    text = FONT_C.read_text(encoding="utf-8")
    body = text.split("font[] PROGMEM = {", 1)[1].split("};", 1)[0]
    values = [int(v, 16) for v in re.findall(r"0x[0-9A-Fa-f]{2}", body)]
    return [values[i * 5 : i * 5 + 5] for i in range(len(values) // 5)]


FONT = load_font()


class Dash:
    """A tiny monochrome 128x64 canvas with Adafruit-like primitives."""

    def __init__(self) -> None:
        self.img = Image.new("1", (W, H), 0)
        self.px = self.img.load()

    def pixel(self, x: int, y: int, value: int = 1) -> None:
        if 0 <= x < W and 0 <= y < H:
            self.px[x, y] = value

    def char(self, x: int, y: int, c: str) -> None:
        # glcdfont.c starts with 32 custom symbols; ASCII codes index it directly.
        idx = ord(c)
        if idx < 0 or idx >= len(FONT):
            return
        cols = FONT[idx]
        for cx in range(5):
            bits = cols[cx]
            for cy in range(7):
                if bits & (1 << cy):
                    self.pixel(x + cx, y + cy)

    def text(self, x: int, y: int, s: str) -> None:
        for i, c in enumerate(s):
            self.char(x + i * 6, y, c)

    def hline(self, x: int, y: int, length: int) -> None:
        for xx in range(x, x + length):
            self.pixel(xx, y)

    def vline(self, x: int, y: int, length: int) -> None:
        for yy in range(y, y + length):
            self.pixel(x, yy)

    def line(self, x0: int, y0: int, x1: int, y1: int) -> None:
        dx = abs(x1 - x0)
        sx = 1 if x0 < x1 else -1
        dy = -abs(y1 - y0)
        sy = 1 if y0 < y1 else -1
        err = dx + dy
        while True:
            self.pixel(x0, y0)
            if x0 == x1 and y0 == y1:
                break
            e2 = 2 * err
            if e2 >= dy:
                err += dy
                x0 += sx
            if e2 <= dx:
                err += dx
                y0 += sy

    def circle(self, cx: int, cy: int, r: int) -> None:
        x = -r
        y = 0
        err = 2 - 2 * r
        while True:
            self.pixel(cx - x, cy + y)
            self.pixel(cx - y, cy - x)
            self.pixel(cx + x, cy - y)
            self.pixel(cx + y, cy + x)
            if x >= 0:
                break
            e = err
            if e <= y:
                y += 1
                err += y
            if e >= x:
                x += 1
                err += x

    def bitmap(self, x: int, y: int, rows: list[int], w: int, h: int) -> None:
        for row in range(h):
            for col in range(w):
                if rows[row] & (0x80 >> col):
                    self.pixel(x + col, y + row)


def plus(d: Dash, x: int, y: int, r: int) -> None:
    d.hline(x - r, y, r * 2 + 1)
    d.vline(x, y - r, r * 2 + 1)


def token(d: Dash, x: int, y: int, name: str, spin: str) -> None:
    if name == "CHECK":
        d.bitmap(x, y, CHECK, 8, 8)
        return
    c = {"O": "o", "SPIN": spin, "QUESTION": "?", "BANG": "!", "STAR": "*"}[name]
    d.char(x + 1, y, c)


def fish(d: Dash, x: int, y: int, facing_right: bool, name: str, spin: str) -> None:
    if facing_right:
        d.text(x, y, "><(((")
        token(d, x + 30, y, name, spin)
        d.char(x + 38, y, ">")
    else:
        d.char(x, y, "<")
        token(d, x + 6, y, name, spin)
        d.text(x + 14, y, ")))><")


def state_token(state: int) -> str:
    return ["O", "SPIN", "QUESTION", "CHECK", "BANG"][state]


def hero_speed(state: int) -> float:
    return [24.0, 11.0, 0.0, 40.0, 0.0][state]


def simulate_positions(until: float) -> list[tuple[float, int, int]]:
    """Integrate the three fish through the demo timeline up to `until`."""
    fish_state = [(76.0, 5, -1), (31.0, 26, 1), (18.0, 47, -1)]
    state = 0
    state_left = DEMO_MS[0] / 1000.0
    dt = 1.0 / 60.0
    t = 0.0
    while t < until:
        step = min(dt, until - t)
        if state_left <= 0:
            state = (state + 1) % 5
            state_left = DEMO_MS[state] / 1000.0
        speeds = [16.0, hero_speed(state), 11.0]
        updated = []
        for i, (x, y, direction) in enumerate(fish_state):
            x += speeds[i] * direction * step
            if x <= 0:
                x, direction = 0.0, 1
            elif x >= W - 43:
                x, direction = float(W - 43), -1
            updated.append((x, y, direction))
        fish_state = updated
        state_left -= step
        t += step
    return fish_state


def draw_frame(anim_time: float, state: int, fish_state: list[tuple[float, int, int]]) -> Image.Image:
    d = Dash()
    g = anim_time

    # ---- bubbles: a deterministic set that looks like the firmware's ----
    for i in range(10):
        bx = (i * 43 + 17 + int(6 * math.sin(g * 0.7 + i))) % W
        by = (63 - (g * (14 + (i * 7) % 18) + i * 19)) % 68
        d.circle(bx, by, 2 if i % 3 == 0 else 1)

    # ---- seaweed ----
    for bx, height, phase in [(6, 24, 0.2), (13, 16, 1.7), (116, 21, 3.1), (123, 13, 4.4)]:
        lx, ly = bx, H - 1
        for i in range(height):
            y = H - 1 - i
            x = int(round(bx + math.sin(g * 2.0 + i * 0.33 + phase) * 2.0))
            x = max(1, min(W - 2, x))
            if i:
                d.line(lx, ly, x, y)
            else:
                d.pixel(x, y)
            if i % 5 == 2:
                d.pixel(x - 1, y)
                d.pixel(x + 1, y)
            lx, ly = x, y
            if i == height - 1:
                if state == 3:
                    plus(d, x, y, 1)
                else:
                    d.pixel(x, y - 1)

    # ---- ambient sparkles ----
    threshold = 0.05 if state == 3 else 0.55
    for i, (sx, sy) in enumerate(
        zip([11, 37, 63, 89, 105, 24, 72, 120], [2, 21, 6, 38, 8, 57, 59, 44])
    ):
        if math.sin(g * 2.7 + i * 1.9) > threshold:
            plus(d, sx, sy, 1 if i % 3 == 0 else 0)

    glitch = (int(g * 1000) // 70) % 3 - 1 if state == 4 else 0
    hero_x = int(round(fish_state[1][0])) + glitch
    hero_y = fish_state[1][1] + int(round(math.sin(g * 1.5 + 1) * 1.1))
    cx, cy = hero_x + 21, hero_y + 3

    # ---- state effects ----
    if state == 1:
        for i in range(6):
            a = g * 2.1 + i * 1.0471976
            x = cx + int(round(math.cos(a) * 22.0))
            y = cy + int(round(math.sin(a) * 9.0))
            plus(d, x, y, 0) if i % 2 == 0 else d.pixel(x, y)
    elif state == 3:
        for i in range(5):
            a = g * 0.9 + i * 1.2566371
            x = cx + int(round(math.cos(a) * 25.0))
            y = cy + int(round(math.sin(a) * 11.0))
            if math.sin(g * 5.0 + i * 1.7) > 0.1:
                plus(d, x, y, 1)
    elif state == 4:
        tick = int(g * 12.0)
        for i in range(3):
            y = (tick * 29 + i * 23 + 9) % H
            length = 4 + ((tick * 13 + i * 7) % 8)
            if i == 0:
                for xx in range(0, length):
                    d.pixel(xx, y)
            elif i == 1:
                for xx in range(W - length, W):
                    d.pixel(xx, y)
            else:
                x = (tick * 17 + 31) % (W - length)
                for xx in range(x, x + length):
                    d.pixel(xx, y)

    spin = SPINNER[int(g * 10.0) & 3]
    for i, (fx, fy, direction) in enumerate(fish_state):
        x = int(round(fx)) + (glitch if i == 1 else 0)
        y = fy + int(round(math.sin(g * 1.5 + i) * 1.1))
        name = state_token(state) if i == 1 else ("O" if i == 0 else "STAR")
        fish(d, x, y, direction > 0, name, spin)

    label = STATE_LABELS[state]
    if label:
        width = len(label) * 6 - 1
        lx = max(1, min(W - 1 - width, cx - width // 2))
        ly = max(0, hero_y - 11)
        d.text(lx, ly, label)

    return d.img.convert("L")


def upscale(img: Image.Image) -> Image.Image:
    return img.resize((W * SS, H * SS), Image.Resampling.NEAREST).convert("RGB")


def main() -> None:
    OUT.mkdir(exist_ok=True)
    # Pick frames near the end of each demo state so the labels are visible.
    times = [8.0, 17.0, 23.0, 29.0, 33.5]
    states = [0, 1, 2, 3, 4]
    frames = []
    for state, t in zip(states, times):
        pos = simulate_positions(t)
        frame = draw_frame(t, state, pos)
        image = upscale(frame)
        image.save(OUT / f"state_{STATE_NAMES[state].lower()}.png")
        frames.append(image)

    # 2-column contact sheet with captions.
    cell_w = W * SS
    cell_h = H * SS
    margin = 40
    caption_h = 42
    gap = 28
    cols = 2
    rows = 3
    sheet_w = margin * 2 + cols * cell_w + (cols - 1) * gap
    sheet_h = margin * 2 + rows * (cell_h + caption_h) + (rows - 1) * gap
    sheet = Image.new("RGB", (sheet_w, sheet_h), (11, 13, 18))
    draw = ImageDraw.Draw(sheet)
    try:
        font = ImageFont.truetype("C:/Windows/Fonts/msyh.ttc", 24)
        small = ImageFont.truetype("C:/Windows/Fonts/msyh.ttc", 17)
    except OSError:
        font = ImageFont.load_default()
        small = ImageFont.load_default()

    titles = ["待命 / IDLE", "思考 / THINK", "等待 / WAIT", "完成 / DONE", "出错 / ERROR"]
    for i, (image, title) in enumerate(zip(frames, titles)):
        col = i % cols
        row = i // cols
        x = margin + col * (cell_w + gap)
        y = margin + row * (cell_h + caption_h + gap)
        sheet.paste(image, (x, y))
        draw.text((x + 4, y + cell_h + 9), title, fill=(225, 235, 245), font=font)

    # Last cell: a compact wiring legend.
    x = margin + (cell_w + gap)
    y = margin + 2 * (cell_h + caption_h + gap)
    draw.text((x + 4, y + 8), "接线", fill=(225, 235, 245), font=font)
    lines = [
        "OLED GND  ->  S2 Mini GND",
        "OLED VDD  ->  S2 Mini 3V3",
        "OLED SCK  ->  GPIO 33",
        "OLED SDA  ->  GPIO 35",
    ]
    for j, line in enumerate(lines):
        draw.text((x + 4, y + 48 + j * 29), line, fill=(150, 200, 230), font=small)

    sheet.save(OUT / "preview_states.png")
    print("wrote", OUT / "preview_states.png")


if __name__ == "__main__":
    main()
