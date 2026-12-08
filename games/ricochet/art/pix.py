"""Shared pixel helpers for the Tetris assets (art units; 1 art px = 1 MODE-20 px = 2x2 MODE-19 px)."""
from PIL import Image, ImageDraw, ImageFont
import numpy as np, math, os

BAYER4 = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16.0 + 1/32

def hexc(h):
    h = h.lstrip('#')
    return tuple(int(h[i:i+2], 16) for i in (0, 2, 4))

# ------------------------------------------------------------------ palette
PAL = {
 # ink / night
 'ink':  '#0e0a14', 'ink2': '#1a1224', 'ink3': '#2a1c34',
 'n0': '#0a0d26', 'n1': '#10153a', 'n2': '#181d4c', 'n3': '#242a62', 'n4': '#35387a', 'n5': '#4d4690',
 'd1': '#6e4a98', 'd2': '#98569a', 'd3': '#c26a8a', 'd4': '#e88f78', 'd5': '#f7bf86',
 # red lacquer / brick
 'r0': '#2a0a14', 'r1': '#531020', 'r2': '#821a2a', 'r3': '#b0242e', 'r4': '#d83a3a', 'r5': '#f2705a',
 # gold
 'g0': '#4a2e10', 'g1': '#8a5a18', 'g2': '#c88a20', 'g3': '#f0c030', 'g4': '#ffe680', 'g5': '#fff6c8',
 # snow / cream
 'w0': '#8a96c0', 'w1': '#b4bedc', 'w2': '#dce2f2', 'w3': '#f6f2e4', 'w4': '#ffffff',
 # domes: emerald / turquoise / blue
 'e0': '#0c3a30', 'e1': '#146a4c', 'e2': '#20a068', 'e3': '#60d090',
 't0': '#0e3c5e', 't1': '#1a6a9a', 't2': '#38a0d0', 't3': '#8ad8f0',
 # stone
 's0': '#2a2a40', 's1': '#44445e', 's2': '#6a6a88', 's3': '#9a9ab4',
}
P = {k: hexc(v) for k, v in PAL.items()}

# piece colours: (lightest, light, base, mid, dark, deepest)
def ramp(l, b, m, d, k, h=None):
    return dict(hi=hexc(h or '#ffffff'), l=hexc(l), b=hexc(b), m=hexc(m), d=hexc(d), k=hexc(k))
PIECE = {
 'I': ramp('#a8f4ff', '#38d8f0', '#18b0d0', '#0c7c9c', '#064860', '#e8ffff'),
 'O': ramp('#fff59a', '#f8d820', '#d8b010', '#a07808', '#604000', '#fffbe0'),
 'T': ramp('#e0a0ff', '#b050e0', '#9038c0', '#62248a', '#341050', '#f6dcff'),
 'S': ramp('#a0f08c', '#48c848', '#30a030', '#1c7020', '#0c3c14', '#e0ffd8'),
 'Z': ramp('#ff9c88', '#ec3830', '#c42020', '#8a1018', '#4c0810', '#ffe0d8'),
 'J': ramp('#a0b8ff', '#4468f0', '#2c48d0', '#1c2c94', '#0c1450', '#dce6ff'),
 'L': ramp('#ffc888', '#f8901c', '#d87010', '#9c4808', '#582400', '#fff0d8'),
 'X': ramp('#9a98b0', '#6c6a84', '#585670', '#403e56', '#282638', '#c8c6d8'),   # dead / game-over tile
}
PIECES = 'IOTSZJL'
SHAPES = {
 'I': ["....", "####", "....", "...."],
 'O': [".##.", ".##.", "....", "...."],
 'T': [".#.", "###", "..."],
 'S': [".##", "##.", "..."],
 'Z': ["##.", ".##", "..."],
 'J': ["#..", "###", "..."],
 'L': ["..#", "###", "..."],
}

class Canvas:
    def __init__(self, w, h, bg=(0, 0, 0, 0)):
        self.w, self.h = w, h
        self.a = np.zeros((h, w, 4), np.uint8)
        self.a[:, :] = bg if len(bg) == 4 else (*bg, 255)
    def px(self, x, y, c):
        x, y = int(x), int(y)
        if 0 <= x < self.w and 0 <= y < self.h:
            if isinstance(c, str): c = P.get(c) or hexc(c)
            self.a[y, x] = (*c[:3], c[3] if len(c) > 3 else 255)
    def get(self, x, y):
        return tuple(self.a[y, x])
    def rect(self, x0, y0, x1, y1, c):  # inclusive
        if isinstance(c, str): c = P.get(c) or hexc(c)
        x0, y0, x1, y1 = max(0, int(x0)), max(0, int(y0)), min(self.w - 1, int(x1)), min(self.h - 1, int(y1))
        if x1 < x0 or y1 < y0: return
        self.a[y0:y1 + 1, x0:x1 + 1] = (*c[:3], c[3] if len(c) > 3 else 255)
    def frame(self, x0, y0, x1, y1, c):
        self.rect(x0, y0, x1, y0, c); self.rect(x0, y1, x1, y1, c)
        self.rect(x0, y0, x0, y1, c); self.rect(x1, y0, x1, y1, c)
    def dpx(self, x, y, t, c1, c2):
        self.px(x, y, c2 if t > BAYER4[int(y) % 4, int(x) % 4] else c1)
    def bitmap(self, x, y, rows, c, ch='#'):
        for j, r in enumerate(rows):
            for i, v in enumerate(r):
                if v == ch: self.px(x + i, y + j, c)
    def paste(self, other, x, y):
        x, y = int(x), int(y)
        for j in range(other.h):
            for i in range(other.w):
                p = other.a[j, i]
                if p[3]: self.px(x + i, y + j, tuple(p))
    def paste_im(self, im, x, y):
        a = np.array(im.convert('RGBA'))
        c = Canvas(a.shape[1], a.shape[0]); c.a = a
        self.paste(c, x, y)
    def crop(self, x, y, w, h):
        c = Canvas(w, h)
        c.a[:] = 0
        sx0, sy0 = max(0, x), max(0, y)
        sx1, sy1 = min(self.w, x + w), min(self.h, y + h)
        c.a[sy0 - y:sy1 - y, sx0 - x:sx1 - x] = self.a[sy0:sy1, sx0:sx1]
        return c
    def copy(self):
        c = Canvas(self.w, self.h); c.a = self.a.copy(); return c
    def img(self, scale=1):
        im = Image.fromarray(self.a, 'RGBA')
        if scale != 1: im = im.resize((self.w * scale, self.h * scale), Image.NEAREST)
        return im
    def save(self, path, scale=1, rgb=False):
        im = self.img(scale)
        if rgb: im = im.convert('RGB')
        im.save(path, optimize=True)
        return im

# ------------------------------------------------------------------ font: Press Start 2P at its native 8px grid (hard 1-bit)
_FONT = ImageFont.truetype(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'fonts', 'PressStart2P.ttf'), 8)
_gcache = {}
def glyph(ch):
    if ch not in _gcache:
        im = Image.new('1', (8, 8), 0)
        d = ImageDraw.Draw(im); d.fontmode = '1'
        d.text((0, 0), ch, font=_FONT, fill=1)
        _gcache[ch] = np.array(im, dtype=bool)
    return _gcache[ch]

def text_w(s): return len(s) * 8
def text(cv, x, y, s, c, shadow=None, scale=1, spacing=0):
    """draw text; glyph cell 8x8 (7 px visible). scale 2 = doubled font."""
    x0 = x
    for ch in s:
        g = glyph(ch)
        for j in range(8):
            for i in range(8):
                if g[j, i]:
                    for sy in range(scale):
                        for sx in range(scale):
                            if shadow: cv.px(x + i * scale + sx + scale, y + j * scale + sy + scale, shadow)
        for j in range(8):
            for i in range(8):
                if g[j, i]:
                    for sy in range(scale):
                        for sx in range(scale):
                            cv.px(x + i * scale + sx, y + j * scale + sy, c)
        x += (8 + spacing) * scale
    return x
def text_c(cv, cx, y, s, c, **k):
    scale = k.get('scale', 1)
    w = len(s) * (8 + k.get('spacing', 0)) * scale - (k.get('spacing', 0) * scale)
    return text(cv, cx - w // 2, y, s, c, **k)

def dim(cv, x0, y0, x1, y1, col, mode='checker'):
    """hard-edged dither dim: darken every other pixel (checker) toward col"""
    if isinstance(col, str): col = P[col]
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            if mode == 'checker' and (x + y) % 2 == 0: cv.px(x, y, col)
            elif mode == 'quarter' and x % 2 == 0 and y % 2 == 0: cv.px(x, y, col)
            elif mode == 'three' and not (x % 2 == 1 and y % 2 == 1): cv.px(x, y, col)
