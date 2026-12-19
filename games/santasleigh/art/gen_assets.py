#!/usr/bin/env python3
"""Generate games/santasleigh/gfx/*.png, INFO/ICON+HERO+THUMB, and includes/layouts.inc.

Alpine Twilight 16-bit SNES pixel-art style:
  - Lavender-violet to warm rose dusk sky, layered snow-capped alpine peaks,
    deep evergreen pines, warm candlelit timber chalets, brick chimneys.
  - Frosted-ice blue & gingerbread-gold bevelled pixel frames with snowflake corners.
  - Clean 1x art-unit rendering scaled by nearest-neighbor (sc = 1, 2, 3) per mode.
"""
from __future__ import annotations
import math
import os
import random
from PIL import Image, ImageDraw

ART = os.path.dirname(os.path.abspath(__file__))
GAME = os.path.dirname(ART)
GFX = os.path.join(GAME, "gfx")
INC = os.path.join(GAME, "includes")
INFO = os.path.join(GAME, "INFO")

os.makedirs(GFX, exist_ok=True)
os.makedirs(INC, exist_ok=True)
os.makedirs(INFO, exist_ok=True)

LAYOUTS = [
    dict(mode=19, sw=1366, sh=768,  sc=2, res="1366x768",  aw=683, ah=384),
    dict(mode=20, sw=683,  sh=384,  sc=1, res="683x384",   aw=683, ah=384),
    dict(mode=16, sw=1920, sh=1080, sc=3, res="1920x1080", aw=640, ah=360),
    dict(mode=11, sw=1280, sh=720,  sc=2, res="1280x720",  aw=640, ah=360),
    dict(mode=1,  sw=800,  sh=600,  sc=1, res="800x600",   aw=800, ah=600),
]

def hx(s: str) -> tuple[int, int, int]:
    s = s.lstrip("#")
    return (int(s[0:2], 16), int(s[2:4], 16), int(s[4:6], 16))

# Alpine Twilight Palette
C = {
    "clear":   (0, 0, 0),
    "ink":     hx("#121024"),
    "ink2":    hx("#1c1836"),
    # Sky dusk gradient (deep violet -> lavender -> rose -> peach)
    "sky0":    hx("#2e245c"),
    "sky1":    hx("#463578"),
    "sky2":    hx("#684d94"),
    "sky3":    hx("#9069a6"),
    "sky4":    hx("#bc84ac"),
    "sky5":    hx("#df9fa6"),
    "sky6":    hx("#f3c2aa"),
    # Clouds
    "cld0":    hx("#543f84"),
    "cld1":    hx("#7d5da0"),
    "cld2":    hx("#b47ea8"),
    "cld3":    hx("#e4a6aa"),
    "cld4":    hx("#f6cfb8"),
    # Far mountains
    "mfar0":   hx("#56568e"),
    "mfar1":   hx("#7274ae"),
    "mfar_sn": hx("#d8daf4"),
    # Near mountains
    "mnr0":    hx("#263060"),
    "mnr1":    hx("#3a4882"),
    "mnr2":    hx("#5468a8"),
    "mnr_sn1": hx("#c4d0f0"),
    "mnr_sn2": hx("#edf2ff"),
    # Pines
    "pine0":   hx("#0e1e34"),
    "pine1":   hx("#18324c"),
    "pine2":   hx("#244a68"),
    "pine3":   hx("#346480"),
    # Snow
    "sn0":     hx("#7c8eb8"),
    "sn1":     hx("#a8bce0"),
    "sn2":     hx("#d4e2f8"),
    "sn3":     hx("#f4f8ff"),
    # Timber / Chalets
    "wd0":     hx("#281812"),
    "wd1":     hx("#42281c"),
    "wd2":     hx("#5e3a28"),
    "wd3":     hx("#7e5034"),
    "wd4":     hx("#9e6a46"),
    # Warm candlelight windows
    "win0":    hx("#b85814"),
    "win1":    hx("#f09420"),
    "win2":    hx("#ffd050"),
    "win3":    hx("#fff4a8"),
    # Brick chimneys
    "brk0":    hx("#441e1a"),
    "brk1":    hx("#6c2e26"),
    "brk2":    hx("#964236"),
    "brk3":    hx("#bc5c4a"),
    # Gold / Gingerbread
    "gld0":    hx("#4a280c"),
    "gld1":    hx("#844c14"),
    "gld2":    hx("#c27e20"),
    "gld3":    hx("#ebb434"),
    "gld4":    hx("#ffe06c"),
    "gld5":    hx("#fff6c4"),
    # Frosted Ice UI Chrome
    "ice0":    hx("#101a38"),
    "ice1":    hx("#1a2a54"),
    "ice2":    hx("#365890"),
    "ice3":    hx("#6490c8"),
    "ice4":    hx("#a4ccf2"),
    "ice5":    hx("#e4f4ff"),
    # Red (Santa / Gifts / Windsock)
    "red0":    hx("#541018"),
    "red1":    hx("#8c1a24"),
    "red2":    hx("#c42830"),
    "red3":    hx("#e84848"),
    "red4":    hx("#ff8070"),
    # Green (Gifts / Holly)
    "grn0":    hx("#0e3824"),
    "grn1":    hx("#1c643c"),
    "grn2":    hx("#309654"),
    "grn3":    hx("#64cc78"),
    # Blue (Gifts)
    "blu0":    hx("#14285c"),
    "blu1":    hx("#244c98"),
    "blu2":    hx("#3c78d0"),
    "blu3":    hx("#78b4f4"),
    # Reindeer brown
    "deer0":   hx("#3c2010"),
    "deer1":   hx("#683a1e"),
    "deer2":   hx("#965830"),
    "deer3":   hx("#c2804c"),
    "deer4":   hx("#e6b682"),
    # Soot
    "soot0":   hx("#242030"),
    "soot1":   hx("#3e3850"),
    "soot2":   hx("#5e5674"),
    "soot3":   hx("#827a98"),
}

BAYER4 = [
    [ 0/16,  8/16,  2/16, 10/16],
    [12/16,  4/16, 14/16,  6/16],
    [ 3/16, 11/16,  1/16,  9/16],
    [15/16,  7/16, 13/16,  5/16],
]

# Crisp 5x7 pixel bitmap font (rendered into 9x9 cells with 1px dark drop shadow)
FONT5X7 = {
    " ": ["00000","00000","00000","00000","00000","00000","00000"],
    "A": ["01110","10001","10001","11111","10001","10001","10001"],
    "B": ["11110","10001","10001","11110","10001","10001","11110"],
    "C": ["01111","10000","10000","10000","10000","10000","01111"],
    "D": ["11110","10001","10001","10001","10001","10001","11110"],
    "E": ["11111","10000","10000","11110","10000","10000","11111"],
    "F": ["11111","10000","10000","11110","10000","10000","10000"],
    "G": ["01111","10000","10000","10111","10001","10001","01110"],
    "H": ["10001","10001","10001","11111","10001","10001","10001"],
    "I": ["01110","00100","00100","00100","00100","00100","01110"],
    "J": ["00111","00010","00010","00010","10010","10010","01100"],
    "K": ["10001","10010","10100","11000","10100","10010","10001"],
    "L": ["10000","10000","10000","10000","10000","10000","11111"],
    "M": ["10001","11011","10101","10101","10001","10001","10001"],
    "N": ["10001","11001","10101","10011","10001","10001","10001"],
    "O": ["01110","10001","10001","10001","10001","10001","01110"],
    "P": ["11110","10001","10001","11110","10000","10000","10000"],
    "Q": ["01110","10001","10001","10001","10101","10010","01101"],
    "R": ["11110","10001","10001","11110","10100","10010","10001"],
    "S": ["01111","10000","10000","01110","00001","00001","11110"],
    "T": ["11111","00100","00100","00100","00100","00100","00100"],
    "U": ["10001","10001","10001","10001","10001","10001","01110"],
    "V": ["10001","10001","10001","10001","10001","01010","00100"],
    "W": ["10001","10001","10001","10101","10101","11011","10001"],
    "X": ["10001","10001","01010","00100","01010","10001","10001"],
    "Y": ["10001","10001","01010","00100","00100","00100","00100"],
    "Z": ["11111","00001","00010","00100","01000","10000","11111"],
    "0": ["01110","10011","10101","10101","11001","10001","01110"],
    "1": ["00100","01100","00100","00100","00100","00100","01110"],
    "2": ["01110","10001","00001","00110","01000","10000","11111"],
    "3": ["11110","00001","00001","01110","00001","00001","11110"],
    "4": ["00010","00110","01010","10010","11111","00010","00010"],
    "5": ["11111","10000","11110","00001","00001","10001","01110"],
    "6": ["01110","10000","11110","10001","10001","10001","01110"],
    "7": ["11111","00001","00010","00100","01000","01000","01000"],
    "8": ["01110","10001","10001","01110","10001","10001","01110"],
    "9": ["01110","10001","10001","01111","00001","00001","01110"],
    ".": ["00000","00000","00000","00000","00000","01100","01100"],
    ",": ["00000","00000","00000","00000","00110","00100","01000"],
    ":": ["00000","01100","01100","00000","01100","01100","00000"],
    "-": ["00000","00000","00000","11111","00000","00000","00000"],
    "+": ["00000","00100","00100","11111","00100","00100","00000"],
    "/": ["00001","00010","00010","00100","01000","01000","10000"],
    "!": ["00100","00100","00100","00100","00100","00000","00100"],
    "?": ["01110","10001","00001","00110","00100","00000","00100"],
    "'": ["00100","00100","01000","00000","00000","00000","00000"],
    "#": ["01010","11111","01010","01010","11111","01010","00000"],
    "%": ["11001","11010","00010","00100","01000","01011","10011"],
    "(": ["00100","01000","10000","10000","10000","01000","00100"],
    ")": ["00100","00010","00001","00001","00001","00010","00100"],
    ">": ["10000","01000","00100","00010","00100","01000","10000"],
    "*": ["00100","10101","01110","11111","01110","10101","00100"],
    "_": ["00000","00000","00000","00000","00000","00000","11111"],
}

SMALL_CHARS = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:-+/!?'#%()>*_"
FS_N = 28  # 28 glyphs per row -> 2 rows = 56 slots (>= len(SMALL_CHARS)=52)

FONT_STYLES = [
    # 0 F_CREAM: crisp snow-cream text
    (C["sn3"], C["sn2"], C["ink"]),
    # 1 F_GOLD: warm gingerbread gold
    (C["gld5"], C["gld3"], C["gld0"]),
    # 2 F_ICE: frosted ice blue
    (C["ice5"], C["ice4"], C["ice0"]),
    # 3 F_GREEN: alpine green (Easy)
    (C["grn3"], C["grn2"], C["grn0"]),
    # 4 F_RED: festive crimson (Hard / alerts)
    (C["red4"], C["red3"], C["red0"]),
    # 5 F_DIM: soft muted lavender
    (C["sn1"], C["sn0"], C["ink"]),
]


class Canvas:
    def __init__(self, w: int, h: int, bg=(0, 0, 0)):
        self.w = w
        self.h = h
        self.img = Image.new("RGB", (w, h), bg)
        self.px = self.img.load()
        self.dr = ImageDraw.Draw(self.img)

    def p(self, x: int, y: int, col):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.px[x, y] = col

    def rect(self, x: int, y: int, w: int, h: int, col):
        if w <= 0 or h <= 0:
            return
        self.dr.rectangle([x, y, x + w - 1, y + h - 1], fill=col)

    def hline(self, x: int, y: int, w: int, col):
        if w > 0 and 0 <= y < self.h:
            self.dr.line([x, y, x + w - 1, y], fill=col)

    def vline(self, x: int, y: int, h: int, col):
        if h > 0 and 0 <= x < self.w:
            self.dr.line([x, y, x, y + h - 1], fill=col)

    def save_scaled(self, path: str, sc: int):
        out = self.img if sc == 1 else self.img.resize((self.w * sc, self.h * sc), Image.NEAREST)
        out.save(path, "PNG", optimize=True)


def draw_glyph(cv: Canvas, ch: str, x: int, y: int, c_top, c_bot, c_sh):
    pat = FONT5X7.get(ch.upper(), FONT5X7["?"])
    for ry, row in enumerate(pat):
        for rx, bit in enumerate(row):
            if bit == "1":
                cv.p(x + rx + 1, y + ry + 1, c_sh)
    for ry, row in enumerate(pat):
        col = c_top if ry < 3 else c_bot
        for rx, bit in enumerate(row):
            if bit == "1":
                cv.p(x + rx, y + ry, col)


def draw_text(cv: Canvas, s: str, x: int, y: int, style_idx: int = 0, scale: int = 1):
    c_top, c_bot, c_sh = FONT_STYLES[style_idx]
    for i, ch in enumerate(s):
        pat = FONT5X7.get(ch.upper(), FONT5X7["?"])
        gx = x + i * (7 * scale if scale > 1 else 7)
        for ry, row in enumerate(pat):
            for rx, bit in enumerate(row):
                if bit == "1":
                    cv.rect(gx + rx * scale + scale, y + ry * scale + scale, scale, scale, c_sh)
        for ry, row in enumerate(pat):
            col = c_top if ry < 3 else c_bot
            for rx, bit in enumerate(row):
                if bit == "1":
                    cv.rect(gx + rx * scale, y + ry * scale, scale, scale, col)


def draw_text_c(cv: Canvas, s: str, cx: int, y: int, style_idx: int = 0, scale: int = 1):
    step = 7 * scale
    w = len(s) * step - scale
    draw_text(cv, s, cx - w // 2, y, style_idx, scale)


def draw_snowflake(cv: Canvas, cx: int, cy: int, r: int = 4, col=None, hi=None):
    col = col or C["ice4"]
    hi = hi or C["ice5"]
    for d in range(-r, r + 1):
        cv.p(cx + d, cy, col)
        cv.p(cx, cy + d, col)
        if abs(d) <= r - 1:
            cv.p(cx + d, cy + d, col)
            cv.p(cx + d, cy - d, col)
    cv.p(cx, cy, hi)
    for dx, dy in [(-r, 0), (r, 0), (0, -r), (0, r)]:
        cv.p(cx + dx, cy + dy, hi)


def draw_frosted_panel(cv: Canvas, x: int, y: int, w: int, h: int, fill_bg=True):
    """Frosted-ice blue beveled pixel frame with snowflake corners."""
    if fill_bg:
        for yy in range(y + 4, y + h - 4):
            t = (yy - y - 4) / max(1, h - 8)
            for xx in range(x + 4, x + w - 4):
                cv.px[xx, yy] = C["ice1"] if t > BAYER4[yy & 3][xx & 3] else C["ice0"]
        # Subtle starry dots inside frame
        rng = random.Random(w * 31 + h)
        for _ in range((w * h) // 650):
            sx = rng.randint(x + 8, x + w - 9)
            sy = rng.randint(y + 8, y + h - 9)
            cv.p(sx, sy, C["ice2"])
    # Outer ink outline
    cv.hline(x + 1, y, w - 2, C["ink"])
    cv.hline(x + 1, y + h - 1, w - 2, C["ink"])
    cv.vline(x, y + 1, h - 2, C["ink"])
    cv.vline(x + w - 1, y + 1, h - 2, C["ink"])
    # Outer bright frost bevel
    cv.hline(x + 1, y + 1, w - 2, C["ice5"])
    cv.vline(x + 1, y + 1, h - 2, C["ice4"])
    cv.hline(x + 1, y + h - 2, w - 2, C["ice2"])
    cv.vline(x + w - 2, y + 1, h - 2, C["ice2"])
    # Mid ice band
    cv.hline(x + 2, y + 2, w - 4, C["ice4"])
    cv.hline(x + 2, y + h - 3, w - 4, C["ice3"])
    cv.vline(x + 2, y + 2, h - 4, C["ice3"])
    cv.vline(x + w - 3, y + 2, h - 4, C["ice3"])
    # Inner bevel
    cv.hline(x + 3, y + 3, w - 6, C["ice2"])
    cv.hline(x + 3, y + h - 4, w - 6, C["ice4"])
    cv.vline(x + 3, y + 3, h - 6, C["ice2"])
    cv.vline(x + w - 4, y + 3, h - 6, C["ice4"])
    # Snowflake corner ornaments
    for cx, cy in [(x + 4, y + 4), (x + w - 5, y + 4), (x + 4, y + h - 5), (x + w - 5, y + h - 5)]:
        draw_snowflake(cv, cx, cy, r=3, col=C["ice3"], hi=C["ice5"])


def draw_gold_plaque(cv: Canvas, cx: int, y: int, w: int, h: int):
    """Ornate gingerbread-gold scrolled title plaque."""
    x = cx - w // 2
    # Main body with curved corners
    for yy in range(y, y + h):
        dy = min(yy - y, y + h - 1 - yy)
        inset = 5 if dy == 0 else (3 if dy == 1 else (1 if dy <= 3 else 0))
        cv.hline(x + inset, yy, w - 2 * inset, C["gld0"])
    for yy in range(y + 1, y + h - 1):
        dy = min(yy - y, y + h - 1 - yy)
        inset = 4 if dy == 1 else (2 if dy <= 3 else 1)
        col = C["gld4"] if dy == 1 else (C["gld3"] if dy == 2 else (C["gld2"] if yy < y + h // 2 else C["gld1"]))
        cv.hline(x + inset, yy, w - 2 * inset, col)
    # Inner warm gingerbread field
    cv.rect(x + 6, y + 5, w - 12, h - 10, C["gld1"])
    cv.rect(x + 7, y + 6, w - 14, h - 12, C["wd1"])
    # Inner gold rim
    cv.hline(x + 6, y + 5, w - 12, C["gld4"])
    cv.hline(x + 6, y + h - 6, w - 12, C["gld2"])
    cv.vline(x + 6, y + 5, h - 10, C["gld3"])
    cv.vline(x + w - 7, y + 5, h - 10, C["gld2"])
    # Top & bottom crest ornaments
    cv.rect(cx - 26, y - 3, 52, 5, C["gld3"])
    cv.hline(cx - 24, y - 4, 48, C["gld4"])
    cv.rect(cx - 18, y + h - 2, 36, 5, C["gld2"])
    draw_snowflake(cv, cx, y + h - 6, r=4, col=C["gld3"], hi=C["gld5"])


def draw_twilight_sky(cv: Canvas, aw: int, ah: int, horizon_y: int):
    """Dithered Alpine Twilight sky with stars and layered dusk clouds."""
    bands = [C["sky0"], C["sky1"], C["sky2"], C["sky3"], C["sky4"], C["sky5"], C["sky6"]]
    n = len(bands) - 1
    for y in range(horizon_y):
        t = (y / max(1, horizon_y - 1)) * n
        i = min(n - 1, int(t))
        frac = t - i
        c0, c1 = bands[i], bands[i + 1]
        for x in range(aw):
            cv.px[x, y] = c1 if frac > BAYER4[y & 3][x & 3] else c0

    # Twinkling twilight stars in upper sky
    rng = random.Random(20261225)
    for _ in range(aw // 10):
        sx = rng.randint(4, aw - 5)
        sy = rng.randint(4, int(horizon_y * 0.55))
        bright = rng.random()
        if bright > 0.85:
            cv.p(sx, sy, C["sn3"])
            cv.p(sx - 1, sy, C["ice4"])
            cv.p(sx + 1, sy, C["ice4"])
            cv.p(sx, sy - 1, C["ice4"])
            cv.p(sx, sy + 1, C["ice4"])
        elif bright > 0.45:
            cv.p(sx, sy, C["sn2"])
        else:
            cv.p(sx, sy, C["cld2"])

    # Soft layered pixel-art dusk clouds
    clouds = [
        (int(aw * 0.14), int(horizon_y * 0.24), 78, 16, C["cld0"], C["cld1"], C["cld2"]),
        (int(aw * 0.52), int(horizon_y * 0.18), 96, 18, C["cld0"], C["cld1"], C["cld2"]),
        (int(aw * 0.86), int(horizon_y * 0.28), 84, 16, C["cld0"], C["cld1"], C["cld2"]),
        (int(aw * 0.28), int(horizon_y * 0.52), 110, 18, C["cld1"], C["cld2"], C["cld3"]),
        (int(aw * 0.72), int(horizon_y * 0.48), 116, 18, C["cld1"], C["cld2"], C["cld3"]),
        (int(aw * 0.10), int(horizon_y * 0.76), 130, 16, C["cld2"], C["cld3"], C["cld4"]),
        (int(aw * 0.55), int(horizon_y * 0.78), 140, 16, C["cld2"], C["cld3"], C["cld4"]),
        (int(aw * 0.92), int(horizon_y * 0.74), 120, 16, C["cld2"], C["cld3"], C["cld4"]),
    ]
    for cx, cy, cw, ch, c_top, c_mid, c_bot in clouds:
        for dx in range(-cw // 2, cw // 2):
            nx = dx / (cw / 2)
            bump = math.cos(nx * 1.5) * 0.7 + math.cos(nx * 4.7 + 0.6) * 0.25 + math.cos(nx * 8.1) * 0.12
            if bump <= 0.05:
                continue
            ht = int(ch * bump)
            for dy in range(-ht, max(2, ht // 3)):
                px, py = cx + dx, cy + dy
                if 0 <= px < aw and 0 <= py < horizon_y:
                    if dy < -ht // 3:
                        cv.px[px, py] = c_top
                    elif dy < 1:
                        cv.px[px, py] = c_mid
                    else:
                        cv.px[px, py] = c_bot


def draw_mountains(cv: Canvas, aw: int, base_y: int):
    """Layered snow-capped alpine mountain silhouettes."""
    # Far mountain range
    far_peaks = [
        (0.06, 86), (0.20, 112), (0.34, 92), (0.48, 122),
        (0.64, 98), (0.78, 118), (0.93, 96),
    ]
    for x in range(aw):
        h = 34.0
        for px_f, ph in far_peaks:
            d = abs(x - px_f * aw)
            val = ph - d * 0.78
            if val > h:
                h = val
        top = int(base_y - h)
        for y in range(max(0, top), base_y):
            dy = y - top
            if dy < 10 + (x % 3) * 2:
                cv.p(x, y, C["mfar_sn"])
            elif dy < 22:
                cv.p(x, y, C["mfar1"])
            else:
                cv.p(x, y, C["mfar0"])

    # Near jagged alpine range
    near_peaks = [
        (0.02, 74), (0.14, 96), (0.27, 78), (0.41, 104),
        (0.56, 84), (0.71, 102), (0.86, 88), (0.98, 76),
    ]
    for x in range(aw):
        h = 22.0
        best_side = 0
        for px_f, ph in near_peaks:
            dx = x - px_f * aw
            val = ph - abs(dx) * 0.96
            if val > h:
                h = val
                best_side = 1 if dx >= 0 else -1
        top = int(base_y - h)
        for y in range(max(0, top), base_y):
            dy = y - top
            ridge = 14 + int(math.sin(x * 0.17) * 4)
            if dy < ridge:
                cv.p(x, y, C["mnr_sn2"] if best_side <= 0 else C["mnr_sn1"])
            elif best_side <= 0:
                cv.p(x, y, C["mnr2"] if dy < ridge + 18 else C["mnr1"])
            else:
                cv.p(x, y, C["mnr1"] if dy < ridge + 12 else C["mnr0"])


def draw_pine_tree(cv: Canvas, cx: int, base_y: int, h: int, w: int, snow: bool = True):
    """Layered snow-dusted alpine evergreen pine."""
    # Trunk
    tw = max(2, w // 6)
    cv.rect(cx - tw // 2, base_y - max(4, h // 7), tw, max(4, h // 7), C["wd0"])
    tiers = max(3, h // 11)
    for t in range(tiers):
        frac = t / max(1, tiers - 1)
        ty = int(base_y - h + frac * (h * 0.72))
        th = max(8, int(h * 0.34))
        tw_tier = max(5, int(w * (0.34 + 0.66 * frac)))
        for dy in range(th):
            hw = int((tw_tier * 0.5) * (dy + 2) / (th + 1))
            for dx in range(-hw, hw + 1):
                px, py = cx + dx, ty + dy
                if 0 <= px < cv.w and 0 <= py < cv.h:
                    if snow and dy < max(2, th // 3) and abs(dx) <= max(1, hw - 1):
                        col = C["sn3"] if dx <= 0 else C["sn2"]
                    elif dx < -hw // 3:
                        col = C["pine2"]
                    elif dx < hw // 3:
                        col = C["pine1"]
                    else:
                        col = C["pine0"]
                    cv.p(px, py, col)


def draw_snow_ground(cv: Canvas, aw: int, ah: int, gy: int):
    """Distant pine treeline + snowy foreground ground bank."""
    # Distant pine silhouette band just above ground
    rng = random.Random(7788)
    for x in range(4, aw, 14):
        ph = rng.randint(18, 34)
        pw = rng.randint(11, 18)
        draw_pine_tree(cv, x + rng.randint(-3, 3), gy + 2, ph, pw, snow=True)

    # Snow ground bank from gy..ah
    for x in range(aw):
        wave = int(math.sin(x * 0.045) * 2 + math.cos(x * 0.11) * 1)
        y0 = gy + wave
        for y in range(max(0, y0), ah):
            dy = y - y0
            if dy < 3:
                col = C["sn3"]
            elif dy < 7:
                col = C["sn2"]
            elif dy < 13:
                col = C["sn1"]
            else:
                col = C["sn0"]
            cv.p(x, y, col)
    # Cozy timber fence posts along the horizon snow line
    for x in range(8, aw, 18):
        cv.rect(x, gy - 6, 3, 8, C["wd1"])
        cv.vline(x, gy - 6, 7, C["wd3"])
        cv.p(x, gy - 7, C["sn3"])
        cv.p(x + 1, gy - 7, C["sn3"])
    cv.hline(0, gy - 4, aw, C["wd2"])
    cv.hline(0, gy - 2, aw, C["wd1"])


def draw_chalet(cv: Canvas, x: int, y: int, style: int, w: int, h: int):
    """Draw a cozy snow-laden alpine timber chalet into (x, y, w, h)."""
    # Clear transparent background already black
    roof_h = h // 2 - 4
    wall_y = y + roof_h
    wall_h = h - roof_h
    wx0 = x + 6
    wx1 = x + w - 6
    ww = wx1 - wx0

    # Timber walls
    cv.rect(wx0, wall_y, ww, wall_h, C["wd1"])
    for wy in range(wall_y, y + h, 4):
        cv.hline(wx0, wy, ww, C["wd0"])
        cv.hline(wx0, wy + 1, ww, C["wd2"])
    # Vertical corner beams
    cv.rect(wx0, wall_y, 3, wall_h, C["wd3"])
    cv.rect(wx1 - 3, wall_y, 3, wall_h, C["wd0"])
    # Stone foundation
    cv.rect(wx0 - 1, y + h - 5, ww + 2, 5, C["mnr0"])
    for sx in range(wx0, wx1 - 3, 7):
        cv.rect(sx, y + h - 4, 5, 3, C["sn0"])

    # Warm glowing windows
    def window(wx: int, wy: int, w_w: int = 10, w_h: int = 10):
        # Soft amber glow around frame
        cv.rect(wx - 2, wy - 2, w_w + 4, w_h + 4, C["wd3"])
        cv.rect(wx - 1, wy - 1, w_w + 2, w_h + 2, C["wd0"])
        cv.rect(wx, wy, w_w, w_h, C["win1"])
        cv.rect(wx + 1, wy + 1, w_w - 2, w_h - 2, C["win2"])
        cv.rect(wx + 2, wy + 2, w_w - 4, max(2, w_h // 2 - 1), C["win3"])
        # Window cross muntins
        cv.vline(wx + w_w // 2, wy, w_h, C["wd1"])
        cv.hline(wx, wy + w_h // 2, w_w, C["wd1"])
        # Snow sill
        cv.hline(wx - 1, wy + w_h + 1, w_w + 2, C["sn3"])

    if style == 0:  # Cozy chalet
        window(wx0 + 7, wall_y + 7, 10, 10)
        window(wx1 - 17, wall_y + 7, 10, 10)
        # Warm wooden door
        dx = x + w // 2 - 5
        cv.rect(dx, y + h - 16, 10, 14, C["wd3"])
        cv.rect(dx + 1, y + h - 15, 8, 12, C["wd2"])
        cv.p(dx + 7, y + h - 9, C["gld4"])
    elif style == 1:  # Wide alpine lodge
        window(wx0 + 6, wall_y + 6, 11, 10)
        window(x + w // 2 - 5, wall_y + 6, 11, 10)
        window(wx1 - 17, wall_y + 6, 11, 10)
        # Lower glow windows
        window(wx0 + 8, wall_y + 20, 9, 8)
        window(wx1 - 17, wall_y + 20, 9, 8)
    else:  # Tall gable house
        window(wx0 + 7, wall_y + 6, 10, 10)
        window(wx1 - 17, wall_y + 6, 10, 10)
        window(wx0 + 7, wall_y + 21, 10, 10)
        window(wx1 - 17, wall_y + 21, 10, 10)

    # Pitched snow-covered roof
    cx = x + w // 2
    for dy in range(roof_h + 3):
        hw = int((w * 0.5) * (dy + 3) / (roof_h + 3))
        ry = y + dy
        # Timber eaves under roof
        cv.hline(cx - hw, ry, hw * 2, C["wd0"])
        # Thick snow blanket on top
        snow_thick = max(3, min(7, roof_h // 4))
        if dy < roof_h - 1:
            cv.hline(cx - hw + 1, ry, max(1, hw * 2 - 2), C["sn2"] if dy < roof_h // 2 else C["sn1"])
            cv.hline(cx - hw + 2, ry, max(1, hw - 2), C["sn3"])
        # Snow ridge highlight
        cv.p(cx, ry, C["sn3"])
        cv.p(cx - 1, ry, C["sn3"])
    # Icicles & snow lip along eaves
    for ix in range(x + 2, x + w - 2, 3):
        ic = 2 + ((ix * 7) % 3)
        cv.vline(ix, wall_y + 1, ic, C["ice5"] if (ix % 6 == 0) else C["sn3"])
    # Attic gable window
    if roof_h >= 18:
        window(cx - 4, y + roof_h // 2 - 2, 8, 8)


def draw_chimney_sprite(cv: Canvas, x: int, y: int, kind: int):
    """Draw 18x20 chimney sprite.
    kind: 0=lit target (warm glow), 1=golden bonus, 2=delivered (snow cap), 3=smoking hazard
    """
    # Base brick shaft: x+2..x+15, y+5..y+19
    if kind == 1:
        b0, b1, b2, b3 = C["gld0"], C["gld1"], C["gld3"], C["gld4"]
    elif kind == 3:
        b0, b1, b2, b3 = C["soot0"], C["soot1"], C["soot2"], C["soot3"]
    else:
        b0, b1, b2, b3 = C["brk0"], C["brk1"], C["brk2"], C["brk3"]

    cv.rect(x + 2, y + 6, 14, 14, b0)
    for row in range(4):
        ry = y + 7 + row * 3
        off = (row % 2) * 3
        for bx in range(x + 3 + off, x + 15, 6):
            bw = min(5, x + 15 - bx)
            cv.rect(bx, ry, bw, 2, b2 if bx < x + 10 else b1)
            cv.p(bx, ry, b3)
    # Chimney rim collar
    cv.rect(x + 1, y + 4, 16, 3, b0)
    cv.hline(x + 2, y + 5, 14, b3 if kind == 1 else C["sn2"])
    cv.hline(x + 2, y + 4, 14, C["gld5"] if kind == 1 else C["sn3"])

    if kind == 0:
        # Warm inviting chimney glow beacon
        cv.rect(x + 4, y + 2, 10, 3, C["win1"])
        cv.rect(x + 5, y + 1, 8, 3, C["win2"])
        cv.rect(x + 6, y + 0, 6, 2, C["win3"])
    elif kind == 1:
        # Golden sparkle beacon
        cv.rect(x + 4, y + 2, 10, 3, C["gld3"])
        cv.rect(x + 5, y + 1, 8, 2, C["gld4"])
        draw_snowflake(cv, x + 9, y + 2, r=2, col=C["gld4"], hi=C["gld5"])
    elif kind == 2:
        # Delivered cozy snow cap + tiny green holly star
        cv.rect(x + 3, y + 3, 12, 2, C["sn3"])
        cv.rect(x + 7, y + 2, 4, 2, C["grn2"])
        cv.p(x + 8, y + 2, C["red3"])
    else:
        # Dark smoking mouth
        cv.rect(x + 4, y + 3, 10, 2, C["soot0"])
        cv.p(x + 6, y + 2, C["soot2"])
        cv.p(x + 10, y + 1, C["soot3"])


def draw_steeple(cv: Canvas, x: int, y: int, w: int, h: int):
    """Tall snow-trimmed alpine church steeple hazard (36x108)."""
    cx = x + w // 2
    # Lower stone/timber tower
    tw = 24
    ty = y + 46
    cv.rect(cx - tw // 2, ty, tw, h - 46, C["wd1"])
    cv.vline(cx - tw // 2, ty, h - 46, C["wd3"])
    cv.vline(cx + tw // 2 - 1, ty, h - 46, C["wd0"])
    # Belfry arches with warm bell glow
    cv.rect(cx - 6, ty + 6, 12, 14, C["ink"])
    cv.rect(cx - 4, ty + 8, 8, 10, C["win1"])
    cv.rect(cx - 2, ty + 10, 4, 6, C["gld4"])
    # Rose window
    cv.rect(cx - 4, ty + 28, 8, 8, C["win2"])
    cv.rect(cx - 2, ty + 30, 4, 4, C["win3"])
    # Pointed spire
    for dy in range(48):
        hw = max(1, int(15 * dy / 47))
        cv.hline(cx - hw, y + dy, hw * 2, C["mnr0"])
        cv.hline(cx - hw + 1, y + dy, max(1, hw), C["sn2"] if dy < 32 else C["sn1"])
        cv.p(cx - hw + 1, y + dy, C["sn3"])
    # Golden cross finial
    cv.vline(cx, y - 0, 7, C["gld4"])
    cv.hline(cx - 2, y + 2, 5, C["gld5"])


def draw_sleigh(cv: Canvas, x: int, y: int, frame: int):
    """Draw Santa's Sleigh + galloping reindeer (76x30)."""
    # Sleigh body (left half: x+2..x+34, y+8..y+28)
    # Golden curved runners
    cv.hline(x + 4, y + 27, 29, C["gld2"])
    cv.hline(x + 3, y + 26, 31, C["gld4"])
    cv.p(x + 34, y + 25, C["gld5"])
    cv.p(x + 35, y + 24, C["gld5"])
    cv.p(x + 35, y + 23, C["gld4"])
    cv.vline(x + 9, y + 22, 5, C["gld3"])
    cv.vline(x + 25, y + 22, 5, C["gld3"])

    # Toy sack overflowing in back
    cv.rect(x + 4, y + 10, 11, 10, C["wd2"])
    cv.rect(x + 5, y + 9, 9, 9, C["wd3"])
    cv.rect(x + 6, y + 7, 4, 4, C["grn2"])
    cv.rect(x + 10, y + 8, 4, 3, C["blu2"])
    cv.p(x + 8, y + 7, C["gld4"])

    # Ornate crimson & gold sleigh hull
    cv.rect(x + 5, y + 16, 26, 7, C["red1"])
    cv.rect(x + 6, y + 17, 24, 5, C["red2"])
    cv.hline(x + 5, y + 16, 26, C["gld4"])
    cv.hline(x + 6, y + 22, 24, C["gld3"])
    # Curved backrest & prow
    cv.rect(x + 2, y + 13, 4, 9, C["red2"])
    cv.vline(x + 2, y + 13, 8, C["gld4"])
    cv.rect(x + 29, y + 14, 4, 8, C["red3"])
    cv.vline(x + 32, y + 14, 8, C["gld5"])

    # Santa Claus
    cv.rect(x + 16, y + 10, 8, 8, C["red3"])       # coat
    cv.hline(x + 16, y + 15, 8, C["ink"])           # belt
    cv.rect(x + 19, y + 15, 2, 2, C["gld4"])        # buckle
    cv.rect(x + 17, y + 6, 6, 5, C["deer4"])        # face
    cv.rect(x + 17, y + 9, 7, 4, C["sn3"])          # fluffy white beard
    cv.rect(x + 16, y + 4, 7, 3, C["red3"])         # Santa hat
    cv.hline(x + 16, y + 6, 7, C["sn3"])            # hat fur trim
    cv.rect(x + 14, y + 5, 2, 2, C["sn3"])          # pom-pom

    # Golden reins to reindeer
    for rx in range(24, 49):
        ry = y + 14 + int(math.sin((rx - 24) * 0.14) * 2)
        cv.p(x + rx, ry, C["gld4"])

    # Companion reindeer (x+44) + Lead reindeer (x+56)
    for idx, rx in enumerate([x + 42, x + 56]):
        bob = (1 if (frame + idx) % 2 == 0 else -1)
        ry = y + 12 + bob
        # Body
        cv.rect(rx, ry + 3, 12, 6, C["deer1"])
        cv.rect(rx + 1, ry + 3, 10, 4, C["deer2"])
        cv.hline(rx + 2, ry + 8, 8, C["deer3"])
        # Red harness collar
        cv.vline(rx + 9, ry + 3, 5, C["red3"])
        cv.p(rx + 9, ry + 6, C["gld4"])
        # Neck & head
        cv.rect(rx + 10, ry - 1, 4, 6, C["deer2"])
        cv.rect(rx + 11, ry - 2, 6, 4, C["deer3"])
        cv.p(rx + 14, ry - 1, C["ink"])  # eye
        if idx == 1:
            # Rudolph's warm glowing nose!
            cv.rect(rx + 16, ry - 1, 2, 2, C["red3"])
            cv.p(rx + 17, ry - 1, C["red4"])
        # Antlers
        cv.vline(rx + 11, ry - 6, 4, C["deer4"])
        cv.p(rx + 10, ry - 5, C["deer4"])
        cv.p(rx + 12, ry - 6, C["deer4"])
        cv.p(rx + 13, ry - 5, C["deer4"])
        # Tail
        cv.p(rx - 1, ry + 3, C["sn3"])
        # Animated galloping legs
        if (frame + idx) % 2 == 0:
            # Extended stride
            cv.line_pts = [(rx + 1, ry + 9), (rx - 1, ry + 12), (rx + 10, ry + 9), (rx + 13, ry + 11)]
            cv.dr.line([rx + 2, ry + 9, rx - 1, ry + 13], fill=C["deer1"])
            cv.dr.line([rx + 4, ry + 9, rx + 2, ry + 13], fill=C["deer0"])
            cv.dr.line([rx + 9, ry + 9, rx + 13, ry + 12], fill=C["deer1"])
            cv.dr.line([rx + 10, ry + 9, rx + 14, ry + 11], fill=C["deer2"])
        else:
            # Tucked stride
            cv.dr.line([rx + 2, ry + 9, rx + 5, ry + 13], fill=C["deer1"])
            cv.dr.line([rx + 4, ry + 9, rx + 7, ry + 12], fill=C["deer0"])
            cv.dr.line([rx + 9, ry + 9, rx + 8, ry + 13], fill=C["deer1"])
            cv.dr.line([rx + 11, ry + 9, rx + 10, ry + 13], fill=C["deer2"])


def draw_gift(cv: Canvas, x: int, y: int, style: int):
    """Colorful 14x14 ribboned gift parcel."""
    if style == 0:
        b0, b1, b2, r1, r2 = C["red0"], C["red2"], C["red3"], C["gld3"], C["gld5"]
    elif style == 1:
        b0, b1, b2, r1, r2 = C["grn0"], C["grn1"], C["grn2"], C["red2"], C["red4"]
    else:
        b0, b1, b2, r1, r2 = C["blu0"], C["blu1"], C["blu2"], C["gld3"], C["gld5"]
    # Box
    cv.rect(x + 1, y + 3, 12, 10, b0)
    cv.rect(x + 2, y + 4, 10, 8, b1)
    cv.rect(x + 2, y + 4, 5, 4, b2)
    # Ribbon
    cv.rect(x + 6, y + 3, 2, 10, r1)
    cv.rect(x + 1, y + 7, 12, 2, r1)
    cv.vline(x + 6, y + 4, 8, r2)
    # Bow on top
    cv.rect(x + 3, y + 1, 3, 2, r2)
    cv.rect(x + 8, y + 1, 3, 2, r2)
    cv.rect(x + 6, y + 2, 2, 2, r1)


def draw_windsock(cv: Canvas, x: int, y: int, state: int):
    """Draw 22x20 rooftop windsock. state: 0=strongL, 1=lightL, 2=calm, 3=lightR, 4=strongR."""
    px = x + 11
    cv.vline(px, y + 3, 17, C["wd3"])
    cv.vline(px + 1, y + 3, 17, C["wd1"])
    cv.p(px, y + 2, C["gld4"])
    if state == 2:
        # Calm drooping sock
        for dy in range(9):
            col = C["red3"] if (dy // 2) % 2 == 0 else C["sn3"]
            cv.rect(px + 2, y + 4 + dy, 3 - dy // 5, 1, col)
    else:
        dir_x = -1 if state < 2 else 1
        strong = (state == 0 or state == 4)
        length = 9 if strong else 6
        for i in range(length):
            sx = px + dir_x * (i + 1)
            droop = 0 if strong else (i // 2)
            h = max(2, 5 - i // 3)
            col = C["red3"] if (i // 2) % 2 == 0 else C["sn3"]
            cv.vline(sx, y + 4 + droop, h, col)


def draw_bell(cv: Canvas, x: int, y: int, lit: bool):
    """12x12 golden sleigh bell life icon."""
    if lit:
        c0, c1, c2, c3 = C["gld0"], C["gld2"], C["gld3"], C["gld5"]
    else:
        c0, c1, c2, c3 = C["ink"], C["mnr0"], C["mnr1"], C["sn0"]
    cv.rect(x + 4, y + 1, 4, 2, c1)
    cv.rect(x + 2, y + 3, 8, 6, c0)
    cv.rect(x + 3, y + 3, 6, 5, c2)
    cv.rect(x + 4, y + 4, 2, 3, c3)
    cv.hline(x + 2, y + 9, 8, c1)
    cv.rect(x + 5, y + 10, 2, 2, c3 if lit else c1)
    if lit:
        # Tiny holly accent
        cv.p(x + 3, y + 2, C["grn2"])
        cv.p(x + 8, y + 2, C["grn2"])
        cv.p(x + 6, y + 2, C["red3"])


def draw_cookies(cv: Canvas, x: int, y: int):
    """16x16 floating milk-and-cookies bonus pickup."""
    # Warm magic aura
    for dx, dy in [(-6,0),(6,0),(0,-6),(0,6),(-4,-4),(4,-4),(-4,4),(4,4)]:
        cv.p(x + 8 + dx, y + 8 + dy, C["gld4"])
    # Milk glass (left)
    cv.rect(x + 2, y + 4, 6, 9, C["ice3"])
    cv.rect(x + 3, y + 5, 4, 7, C["sn3"])
    cv.hline(x + 3, y + 5, 4, C["ice5"])
    # Cookie (right)
    cv.rect(x + 8, y + 6, 6, 6, C["wd3"])
    cv.rect(x + 9, y + 7, 4, 4, C["deer3"])
    cv.p(x + 10, y + 8, C["wd0"])
    cv.p(x + 12, y + 9, C["wd0"])
    cv.p(x + 9, y + 10, C["wd0"])


def draw_soot(cv: Canvas, x: int, y: int, frame: int):
    """12x12 rising chimney soot puff."""
    r = 4 if frame == 0 else 5
    cx, cy = x + 6, y + 6
    for dy in range(-r, r + 1):
        for dx in range(-r, r + 1):
            d2 = dx * dx + dy * dy
            if d2 <= r * r:
                col = C["soot3"] if (dx + dy < -2) else (C["soot2"] if d2 < (r - 1) ** 2 else C["soot1"])
                cv.p(cx + dx, cy + dy, col)


def draw_sparkle(cv: Canvas, x: int, y: int, frame: int):
    """16x16 golden delivery sparkle burst (3 frames)."""
    cx, cy = x + 8, y + 8
    r = 3 + frame * 2
    draw_snowflake(cv, cx, cy, r=r, col=C["gld3"], hi=C["gld5"])
    if frame >= 1:
        for dx, dy in [(-r, -2), (r, 2), (-2, r), (2, -r)]:
            cv.p(cx + dx, cy + dy, C["win3"])


# Sprite sheet coordinates (in art pixels; sheet is 400 x 300)
SH_W, SH_H = 400, 300
SH_SLEIGH_X, SH_SLEIGH_Y, SLEIGH_W, SLEIGH_H = 0, 0, 76, 30
SH_GIFT_X, SH_GIFT_Y, GIFT_SZ = 160, 0, 14
SH_CHIM_X, SH_CHIM_Y, CHIM_W, CHIM_H = 210, 0, 18, 20
SH_SOCK_X, SH_SOCK_Y, SOCK_W, SOCK_H = 290, 0, 22, 20
SH_BELL_X, SH_BELL_Y, BELL_SZ = 160, 18, 12
SH_COOK_X, SH_COOK_Y, COOK_SZ = 190, 18, 16
SH_SOOT_X, SH_SOOT_Y, SOOT_SZ = 210, 22, 12
SH_SPARK_X, SH_SPARK_Y, SPARK_SZ = 240, 22, 16
SH_SNOW_X, SH_SNOW_Y = 294, 22

# Houses & hazards on sheet row y=42..152
SH_HOUSE0_X, SH_HOUSE0_Y, H0_W, H0_H = 0, 42, 68, 56
SH_HOUSE1_X, SH_HOUSE1_Y, H1_W, H1_H = 72, 42, 84, 62
SH_HOUSE2_X, SH_HOUSE2_Y, H2_W, H2_H = 160, 42, 64, 68
SH_PINE_X,   SH_PINE_Y,   HP_W, HP_H = 228, 42, 38, 92
SH_STEEP_X,  SH_STEEP_Y,  HS_W, HS_H = 270, 42, 36, 108
# Dither tile for dialog dimming (8x8)
SH_DITHER_X, SH_DITHER_Y = 320, 42
# Font sheet starts at y=160: 6 styles x 18px = 108px -> 268 <= 300
FS_Y = 160


def build_sheet() -> Canvas:
    cv = Canvas(SH_W, SH_H, C["clear"])
    # Sleigh (2 gallop frames)
    draw_sleigh(cv, SH_SLEIGH_X, SH_SLEIGH_Y, 0)
    draw_sleigh(cv, SH_SLEIGH_X + SLEIGH_W + 2, SH_SLEIGH_Y, 1)
    # 3 gift styles
    for i in range(3):
        draw_gift(cv, SH_GIFT_X + i * GIFT_SZ, SH_GIFT_Y, i)
    # 4 chimney types
    for i in range(4):
        draw_chimney_sprite(cv, SH_CHIM_X + i * CHIM_W, SH_CHIM_Y, i)
    # 5 windsock states
    for i in range(5):
        draw_windsock(cv, SH_SOCK_X + i * SOCK_W, SH_SOCK_Y, i)
    # Sleigh bells (lit & dim)
    draw_bell(cv, SH_BELL_X, SH_BELL_Y, True)
    draw_bell(cv, SH_BELL_X + BELL_SZ, SH_BELL_Y, False)
    # Milk & cookies
    draw_cookies(cv, SH_COOK_X, SH_COOK_Y)
    # Soot puffs (2 frames)
    draw_soot(cv, SH_SOOT_X, SH_SOOT_Y, 0)
    draw_soot(cv, SH_SOOT_X + SOOT_SZ, SH_SOOT_Y, 1)
    # Sparkle burst (3 frames)
    for i in range(3):
        draw_sparkle(cv, SH_SPARK_X + i * SPARK_SZ, SH_SPARK_Y, i)
    # Snowflakes (small 2x2 and medium 3x3)
    cv.rect(SH_SNOW_X, SH_SNOW_Y, 2, 2, C["sn3"])
    cv.p(SH_SNOW_X + 5, SH_SNOW_Y + 0, C["sn3"])
    cv.p(SH_SNOW_X + 4, SH_SNOW_Y + 1, C["ice5"])
    cv.p(SH_SNOW_X + 5, SH_SNOW_Y + 1, C["sn3"])
    cv.p(SH_SNOW_X + 6, SH_SNOW_Y + 1, C["ice5"])
    cv.p(SH_SNOW_X + 5, SH_SNOW_Y + 2, C["sn3"])

    # Houses & hazards
    draw_chalet(cv, SH_HOUSE0_X, SH_HOUSE0_Y, 0, H0_W, H0_H)
    draw_chalet(cv, SH_HOUSE1_X, SH_HOUSE1_Y, 1, H1_W, H1_H)
    draw_chalet(cv, SH_HOUSE2_X, SH_HOUSE2_Y, 2, H2_W, H2_H)
    draw_pine_tree(cv, SH_PINE_X + HP_W // 2, SH_PINE_Y + HP_H - 1, HP_H - 4, HP_W - 2, snow=True)
    draw_steeple(cv, SH_STEEP_X, SH_STEEP_Y, HS_W, HS_H)

    # 8x8 dither tile (checkerboard of twilight ink over black transparent)
    for yy in range(8):
        for xx in range(8):
            if (xx + yy) % 2 == 0:
                cv.p(SH_DITHER_X + xx, SH_DITHER_Y + yy, C["ink"])

    # Pixel font sheet: 6 styles x 2 rows x 28 glyphs of 9x9
    for st_idx, (c_top, c_bot, c_sh) in enumerate(FONT_STYLES):
        sy0 = FS_Y + st_idx * 18
        for k, ch in enumerate(SMALL_CHARS):
            gx = (k % FS_N) * 9 + 1
            gy = sy0 + (k // FS_N) * 9 + 1
            draw_glyph(cv, ch, gx, gy, c_top, c_bot, c_sh)

    return cv


def build_game_backdrop(aw: int, ah: int) -> Canvas:
    cv = Canvas(aw, ah, C["sky0"])
    gy = ah - 18
    draw_twilight_sky(cv, aw, ah, gy)
    draw_mountains(cv, aw, gy - 6)
    draw_snow_ground(cv, aw, ah, gy)
    return cv


def build_title_backdrop(aw: int, ah: int, geom: dict) -> Canvas:
    cv = build_game_backdrop(aw, ah)
    gy = ah - 18
    # Cozy village chalets flanking the menu panel (so title matches Alpine Twilight mockup!)
    draw_chalet(cv, 16, gy - H0_H + 2, 0, H0_W, H0_H)
    draw_chimney_sprite(cv, 16 + 44, gy - H0_H - 10, 0)
    draw_chalet(cv, aw - H1_W - 18, gy - H1_H + 2, 1, H1_W, H1_H)
    draw_chimney_sprite(cv, aw - H1_W + 10, gy - H1_H - 10, 1)
    # Framing snow-covered pines at edges
    draw_pine_tree(cv, 12, gy + 4, 78, 34, snow=True)
    draw_pine_tree(cv, aw - 14, gy + 4, 86, 36, snow=True)

    # Ornate gingerbread-gold title plaque centered above menu
    cx = aw // 2
    ty = geom["ty"]
    draw_gold_plaque(cv, cx, ty, 244, 76)
    draw_text_c(cv, "SANTA'S", cx, ty + 11, style_idx=1, scale=2)
    draw_text_c(cv, "SLEIGH",  cx, ty + 31, style_idx=1, scale=3)

    # Sleigh silhouette flanking left, reindeer silhouette flanking right
    draw_sleigh(cv, cx - 210, ty + 22, 0)
    # Frosted-ice menu box
    draw_frosted_panel(cv, geom["mx"], geom["my"], geom["mw"], geom["mh"], fill_bg=True)
    return cv


def build_scores_backdrop(aw: int, ah: int, geom: dict) -> Canvas:
    cv = build_game_backdrop(aw, ah)
    gy = ah - 18
    # Subtle village silhouettes at bottom edges
    draw_chalet(cv, 14, gy - H0_H + 4, 0, H0_W, H0_H)
    draw_chalet(cv, aw - H0_W - 14, gy - H0_H + 4, 2, H0_W, H0_H)

    cx = aw // 2
    # Golden HIGH SCORES heading with snowflake accents
    hy = geom["hy"]
    draw_text_c(cv, "HIGH SCORES", cx, hy, style_idx=1, scale=2)
    draw_snowflake(cv, cx - 96, hy + 7, r=5, col=C["ice4"], hi=C["ice5"])
    draw_snowflake(cv, cx + 96, hy + 7, r=5, col=C["ice4"], hi=C["ice5"])

    # Three frosted-ice columns: EASY, MEDIUM, HARD
    pw = geom["spw"]
    ph = geom["sph"]
    gap = geom["sgap"]
    sx0 = geom["sx0"]
    sy0 = geom["sy0"]
    titles = [("EASY", 3), ("MEDIUM", 1), ("HARD", 4)]
    for i, (label, st) in enumerate(titles):
        px = sx0 + i * (pw + gap)
        draw_frosted_panel(cv, px, sy0, pw, ph, fill_bg=True)
        draw_text_c(cv, label, px + pw // 2, sy0 + 9, style_idx=st, scale=1)
        cv.hline(px + 8, sy0 + 33, pw - 16, C["ice3"])

    # Bottom frosted ESC button
    bw, bh = 216, 22
    bx = cx - bw // 2
    by = geom["sby"]
    draw_frosted_panel(cv, bx, by, bw, bh, fill_bg=True)
    return cv


def build_dialog_frame(w: int, h: int) -> Canvas:
    cv = Canvas(w + 4, h + 4, C["clear"])
    draw_frosted_panel(cv, 2, 2, w, h, fill_bg=True)
    return cv


def build_hero_and_icon():
    """640x360 Alpine Twilight hero scene (NO text/logo) + 160x90 thumb + 32x32 icon."""
    aw, ah = 640, 360
    cv = build_game_backdrop(aw, ah)
    gy = ah - 18
    # Cozy snowy alpine village across the bottom
    draw_chalet(cv, 36, gy - H0_H + 2, 0, H0_W, H0_H)
    draw_chimney_sprite(cv, 36 + 44, gy - H0_H - 10, 0)
    draw_chalet(cv, 150, gy - H2_H + 2, 2, H2_W, H2_H)
    draw_chimney_sprite(cv, 150 + 22, gy - H2_H - 10, 1)
    draw_chalet(cv, 290, gy - H1_H + 2, 1, H1_W, H1_H)
    draw_chimney_sprite(cv, 290 + 54, gy - H1_H - 10, 0)
    draw_windsock(cv, 290 + 14, gy - H1_H - 14, 3)
    draw_chalet(cv, 448, gy - H0_H + 2, 0, H0_W, H0_H)
    draw_chimney_sprite(cv, 448 + 44, gy - H0_H - 10, 0)
    draw_pine_tree(cv, 124, gy + 2, 68, 28, snow=True)
    draw_pine_tree(cv, 418, gy + 2, 74, 30, snow=True)
    draw_pine_tree(cv, 576, gy + 2, 92, 38, snow=True)
    draw_pine_tree(cv, 616, gy + 4, 108, 42, snow=True)

    # Santa's sleigh flying across the twilight sky dropping a glowing gift!
    draw_sleigh(cv, 206, 98, 0)
    draw_gift(cv, 232, 168, 0)
    draw_sparkle(cv, 231, 160, 1)
    draw_cookies(cv, 390, 126)

    # Gentle snowfall
    rng = random.Random(1225)
    for _ in range(55):
        sx = rng.randint(6, aw - 6)
        sy = rng.randint(6, gy - 8)
        sz = 2 if rng.random() > 0.6 else 1
        cv.rect(sx, sy, sz, sz, C["sn3"] if sz == 2 else C["ice5"])

    hero_path = os.path.join(INFO, "HERO.PNG")
    cv.img.save(hero_path, "PNG", optimize=True)
    thumb = cv.img.resize((160, 90), Image.LANCZOS)
    thumb.save(os.path.join(INFO, "THUMB.PNG"), "PNG", optimize=True)

    # 32x32 crisp pixel-art icon: Santa's sleigh + gift on Alpine Twilight badge
    ic = Canvas(32, 32, C["sky0"])
    for y in range(32):
        col = C["sky0"] if y < 8 else (C["sky2"] if y < 16 else (C["sky4"] if y < 24 else C["sn2"]))
        ic.hline(0, y, 32, col)
    # Frosted border
    ic.hline(0, 0, 32, C["ice5"])
    ic.hline(0, 31, 32, C["ice3"])
    ic.vline(0, 0, 32, C["ice4"])
    ic.vline(31, 0, 32, C["ice3"])
    # Mini crimson & gold sleigh + gift
    ic.hline(4, 21, 18, C["gld4"])
    ic.p(22, 20, C["gld5"])
    ic.p(23, 19, C["gld5"])
    ic.rect(5, 14, 16, 6, C["red2"])
    ic.hline(5, 14, 16, C["gld4"])
    ic.rect(12, 9, 5, 5, C["red3"])
    ic.rect(13, 7, 4, 3, C["sn3"])
    ic.rect(12, 5, 5, 2, C["red3"])
    # Mini gift dropping
    ic.rect(22, 11, 7, 7, C["red2"])
    ic.vline(25, 11, 7, C["gld4"])
    ic.hline(22, 14, 7, C["gld4"])
    # Snowflakes
    ic.p(5, 6, C["sn3"])
    ic.p(26, 6, C["sn3"])
    ic.p(8, 26, C["sn3"])
    ic.img.save(os.path.join(INFO, "ICON.PNG"), "PNG", optimize=True)


def layout_geom(aw: int, ah: int) -> dict:
    gy = ah - 18
    # Title & Menu panel (centered vertically and horizontally)
    mw, mh = 236, 120
    # Plaque is 76px tall, gap 16px, menu is 120px -> total 212px
    top_block = max(16, (ah - 216) // 2 - 6)
    ty = top_block
    mx = (aw - mw) // 2
    my = ty + 90

    # High scores: 3 side-by-side frosted columns centered vertically
    spw = 198 if aw < 720 else 230
    sgap = 10 if aw < 720 else 16
    total_w = spw * 3 + sgap * 2
    sx0 = (aw - total_w) // 2
    # Vertical fit: heading (22) + gap (10) + panels (246) + gap (8) + button (22) = 308px
    sph = 242
    block_h = 22 + 10 + sph + 8 + 22
    hy = max(12, (ah - block_h) // 2)
    sy0 = hy + 32
    sby = sy0 + sph + 8

    # Flight corridor (consistent art-pixel height above village!)
    fly_min = max(24, gy - 320)
    fly_max = gy - 118
    vill_y = gy - 114

    return dict(
        gy=gy, ty=ty, mx=mx, my=my, mw=mw, mh=mh,
        hy=hy, sx0=sx0, sy0=sy0, spw=spw, sph=sph, sgap=sgap, sby=sby,
        fly_min=fly_min, fly_max=fly_max, vill_y=vill_y,
    )


def write_layouts_inc(geoms: list[tuple[dict, dict]]):
    lines = [
        "' layouts.inc - generated by art/gen_assets.py; do not edit by hand.",
        f"const LAY_N = {len(geoms)}",
        "",
        f"const SMALL$ = \"{SMALL_CHARS}\"",
        f"const FS_N = {FS_N}, FS_Y = {FS_Y}",
        "const F_CREAM = 0, F_GOLD = 1, F_ICE = 2, F_GREEN = 3, F_RED = 4, F_DIM = 5",
        "",
        f"const SH_SLEIGH_X = {SH_SLEIGH_X}, SH_SLEIGH_Y = {SH_SLEIGH_Y}, SLEIGH_W = {SLEIGH_W}, SLEIGH_H = {SLEIGH_H}",
        f"const SH_GIFT_X = {SH_GIFT_X}, SH_GIFT_Y = {SH_GIFT_Y}, GIFT_SZ = {GIFT_SZ}",
        f"const SH_CHIM_X = {SH_CHIM_X}, SH_CHIM_Y = {SH_CHIM_Y}, CHIM_W = {CHIM_W}, CHIM_H = {CHIM_H}",
        f"const SH_SOCK_X = {SH_SOCK_X}, SH_SOCK_Y = {SH_SOCK_Y}, SOCK_W = {SOCK_W}, SOCK_H = {SOCK_H}",
        f"const SH_BELL_X = {SH_BELL_X}, SH_BELL_Y = {SH_BELL_Y}, BELL_SZ = {BELL_SZ}",
        f"const SH_COOK_X = {SH_COOK_X}, SH_COOK_Y = {SH_COOK_Y}, COOK_SZ = {COOK_SZ}",
        f"const SH_SOOT_X = {SH_SOOT_X}, SH_SOOT_Y = {SH_SOOT_Y}, SOOT_SZ = {SOOT_SZ}",
        f"const SH_SPARK_X = {SH_SPARK_X}, SH_SPARK_Y = {SH_SPARK_Y}, SPARK_SZ = {SPARK_SZ}",
        f"const SH_SNOW_X = {SH_SNOW_X}, SH_SNOW_Y = {SH_SNOW_Y}",
        f"const SH_HOUSE0_X = {SH_HOUSE0_X}, SH_HOUSE0_Y = {SH_HOUSE0_Y}, H0_W = {H0_W}, H0_H = {H0_H}",
        f"const SH_HOUSE1_X = {SH_HOUSE1_X}, SH_HOUSE1_Y = {SH_HOUSE1_Y}, H1_W = {H1_W}, H1_H = {H1_H}",
        f"const SH_HOUSE2_X = {SH_HOUSE2_X}, SH_HOUSE2_Y = {SH_HOUSE2_Y}, H2_W = {H2_W}, H2_H = {H2_H}",
        f"const SH_PINE_X = {SH_PINE_X}, SH_PINE_Y = {SH_PINE_Y}, HP_W = {HP_W}, HP_H = {HP_H}",
        f"const SH_STEEP_X = {SH_STEEP_X}, SH_STEEP_Y = {SH_STEEP_Y}, HS_W = {HS_W}, HS_H = {HS_H}",
        f"const SH_DITHER_X = {SH_DITHER_X}, SH_DITHER_Y = {SH_DITHER_Y}",
        "",
        f"const C_BG = rgb({C['sky0'][0]}, {C['sky0'][1]}, {C['sky0'][2]})",
        f"const C_ICE0 = rgb({C['ice0'][0]}, {C['ice0'][1]}, {C['ice0'][2]})",
        f"const C_ICE1 = rgb({C['ice1'][0]}, {C['ice1'][1]}, {C['ice1'][2]})",
        f"const C_ICE2 = rgb({C['ice2'][0]}, {C['ice2'][1]}, {C['ice2'][2]})",
        f"const C_ICE3 = rgb({C['ice3'][0]}, {C['ice3'][1]}, {C['ice3'][2]})",
        f"const C_ICE4 = rgb({C['ice4'][0]}, {C['ice4'][1]}, {C['ice4'][2]})",
        f"const C_GLD3 = rgb({C['gld3'][0]}, {C['gld3'][1]}, {C['gld3'][2]})",
        f"const C_GLD4 = rgb({C['gld4'][0]}, {C['gld4'][1]}, {C['gld4'][2]})",
        "",
        "const DLG_PAUSE_W = 292, DLG_PAUSE_H = 166",
        "const DLG_CLEAR_W = 304, DLG_CLEAR_H = 172",
        "const DLG_OVER_W  = 304, DLG_OVER_H  = 186",
        "const DLG_NAME_W  = 304, DLG_NAME_H  = 160",
        "",
        "dim lay.ws(LAY_N - 1) = (" + ", ".join(str(L["sw"]) for L, _ in geoms) + ")",
        "dim lay.hs(LAY_N - 1) = (" + ", ".join(str(L["sh"]) for L, _ in geoms) + ")",
        "",
        "sub lay.set(i)",
        "  select case i",
    ]
    for idx, (L, g) in enumerate(geoms):
        lines += [
            f"    case {idx}",
            f"      lay.mode = {L['mode']} : lay.W = {L['sw']} : lay.H = {L['sh']} : lay.sc = {L['sc']}",
            f"      lay.aw = {L['aw']} : lay.ah = {L['ah']} : lay.res$ = \"{L['res']}\"",
            f"      lay.gy = {g['gy']} : lay.vill_y = {g['vill_y']} : lay.fly_min = {g['fly_min']} : lay.fly_max = {g['fly_max']}",
            f"      lay.mx = {g['mx']} : lay.my = {g['my']} : lay.mw = {g['mw']} : lay.mh = {g['mh']}",
            f"      lay.sx0 = {g['sx0']} : lay.sy0 = {g['sy0']} : lay.spw = {g['spw']} : lay.sph = {g['sph']}",
            f"      lay.sgap = {g['sgap']} : lay.sby = {g['sby']}",
        ]
    lines += [
        "  end select",
        "end sub",
        "",
    ]
    with open(os.path.join(INC, "layouts.inc"), "w", encoding="utf-8") as fh:
        fh.write("\n".join(lines))


def main():
    sheet = build_sheet()
    dlg_pause = build_dialog_frame(292, 166)
    dlg_clear = build_dialog_frame(304, 172)
    dlg_over  = build_dialog_frame(304, 186)
    dlg_name  = build_dialog_frame(304, 160)

    geoms = []
    seen_res = set()
    for L in LAYOUTS:
        g = layout_geom(L["aw"], L["ah"])
        geoms.append((L, g))
        res = L["res"]
        sc = L["sc"]
        if res in seen_res:
            continue
        seen_res.add(res)
        print(f"Generating {res} (aw={L['aw']} ah={L['ah']} sc={sc})...")
        sheet.save_scaled(os.path.join(GFX, f"sheet_{res}.png"), sc)
        build_game_backdrop(L["aw"], L["ah"]).save_scaled(os.path.join(GFX, f"game_{res}.png"), sc)
        build_title_backdrop(L["aw"], L["ah"], g).save_scaled(os.path.join(GFX, f"title_{res}.png"), sc)
        build_scores_backdrop(L["aw"], L["ah"], g).save_scaled(os.path.join(GFX, f"scores_{res}.png"), sc)
        dlg_pause.save_scaled(os.path.join(GFX, f"dlg_pause_{res}.png"), sc)
        dlg_clear.save_scaled(os.path.join(GFX, f"dlg_clear_{res}.png"), sc)
        dlg_over.save_scaled(os.path.join(GFX, f"dlg_over_{res}.png"), sc)
        dlg_name.save_scaled(os.path.join(GFX, f"dlg_name_{res}.png"), sc)

    write_layouts_inc(geoms)
    build_hero_and_icon()
    print("Done! Assets written to gfx/, INFO/, and includes/layouts.inc.")


if __name__ == "__main__":
    main()
