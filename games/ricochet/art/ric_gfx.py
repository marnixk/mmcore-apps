"""RICOCHET art kit: palette, sprites, scene, logo, UI.  All in ART UNITS (640x360 layout; x2 = 1280x720, x3 = 1920x1080).
Hand-authored pixel art drawn with numpy/PIL; no AA, no blur. Font = Press Start 2P at its native 8px grid (same as Tetris)."""
import random, math
from pix import *

W, H = 640, 360
def add(**kw):
    for k, v in kw.items():
        PAL[k] = v; P[k] = hexc(v)

# --- theme palette: night observatory (indigo), brass, jewel crystals
add(
    # brass / copper
    c0='#3a1a10', c1='#7a3420', c2='#b4532a', c3='#e47a34', c4='#ffb066',
    # magenta crystal
    m0='#2c0c36', m1='#5e1a6a', m2='#9a2c9a', m3='#d65cc8', m4='#ffb4f0',
    # violet crystal
    v0='#1c1240', v1='#3a2878', v2='#6248b8', v3='#9c86ee', v4='#e2d8ff',
    # well interior
    k0='#070818', k1='#0c0f28', k2='#151a3e', k3='#20285a',
    # terrace stone
    q0='#0e0c22', q1='#181638', q2='#24204c', q3='#332c66', q4='#4a3f86',
    # extrusion
    x0='#1a0c30', x1='#2e1650', x2='#46207a',
)

# block HP tiers, cool -> hot.  (outline, dark, base, light, glint)
TIERS = [
    ('#06304a', '#126c9a', '#1e9cd0', '#6ad4f2', '#d8faff'),   # 0 cyan     safe
    ('#0a3820', '#1a7036', '#2fa64a', '#84dc72', '#e2ffd2'),   # 1 green
    ('#4a3406', '#9c720e', '#dcac1c', '#f6dc6c', '#fffbe0'),   # 2 yellow
    ('#4e1c06', '#a64a10', '#e8761c', '#ffb466', '#fff0d8'),   # 3 orange
    ('#44060e', '#921a24', '#d23434', '#ff7c6c', '#ffe0d8'),   # 4 red
    ('#3a0636', '#841670', '#c42e98', '#f078d0', '#ffe2f6'),   # 5 magenta  danger
]
TIERS = [tuple(hexc(c) for c in t) for t in TIERS]
def tier_of(hp, balls):
    r = hp / max(1, balls)
    for i, lim in enumerate((0.25, 0.5, 0.75, 1.0, 1.5)):
        if r <= lim: return i
    return 5

# --------------------------------------------------------------- 4x7 block digits (hand-drawn)
DIG = {
 '0': [".##.", "#..#", "#..#", "#..#", "#..#", "#..#", ".##."],
 '1': [".#..", "##..", ".#..", ".#..", ".#..", ".#..", "###."],
 '2': [".##.", "#..#", "...#", "..#.", ".#..", "#...", "####"],
 '3': ["###.", "...#", "...#", ".##.", "...#", "...#", "###."],
 '4': ["..#.", ".##.", "#.#.", "#.#.", "####", "..#.", "..#."],
 '5': ["####", "#...", "###.", "...#", "...#", "#..#", ".##."],
 '6': [".##.", "#...", "#...", "###.", "#..#", "#..#", ".##."],
 '7': ["####", "...#", "..#.", "..#.", ".#..", ".#..", ".#.."],
 '8': [".##.", "#..#", "#..#", ".##.", "#..#", "#..#", ".##."],
 '9': [".##.", "#..#", "#..#", ".###", "...#", "...#", ".##."],
 'x': ["....", "....", "#..#", ".##.", ".##.", "#..#", "...."],
}
def digits(cv, x, y, s, c, sh):
    """4x7 digits, 1px gap, drop shadow right+down"""
    for pass_ in (0, 1):
        xx = x
        for ch in s:
            rows = DIG[ch]
            if pass_ == 0:
                cv.bitmap(xx + 1, y + 1, rows, sh)
            else:
                cv.bitmap(xx, y, rows, c)
            xx += 5
def digits_w(s): return len(s) * 5 - 1

# --------------------------------------------------------------- tiles (CELL = 20 art units)
CELL = 20
CLEAR = (0, 0, 0, 0)

def block(cv, x, y, hp, balls, n=CELL, label=True):
    """jewel block in a CELLxCELL cell at x,y (1px gap each side)"""
    k, d, b, l, hi = TIERS[tier_of(hp, balls)]
    x0, y0, x1, y1 = x + 1, y + 1, x + n - 2, y + n - 2
    cv.rect(x0, y0, x1, y1, k)
    cv.rect(x0 + 1, y0 + 1, x1 - 1, y1 - 1, b)
    cv.rect(x0 + 1, y0 + 1, x1 - 1, y0 + 1, hi)          # top glint
    cv.rect(x0 + 1, y0 + 2, x1 - 1, y0 + 2, l)
    cv.rect(x0 + 1, y0 + 1, x0 + 1, y1 - 1, l)            # left light
    cv.rect(x0 + 1, y1 - 2, x1 - 1, y1 - 1, d)            # bottom shade
    cv.rect(x1 - 1, y0 + 2, x1 - 1, y1 - 1, d)            # right shade
    cv.px(x0 + 1, y0 + 1, hi); cv.px(x0 + 2, y0 + 3, hi)  # corner glint
    # cut outline corners
    for (cx, cy) in ((x0, y0), (x1, y0), (x0, y1), (x1, y1)): cv.px(cx, cy, CLEAR if cv.a[cy, cx][3] == 0 else cv.get(cx, cy)) if False else None
    if label:
        s = str(hp)
        tw = digits_w(s)
        digits(cv, x + (n - tw) // 2, y + (n - 7) // 2, s, P['w4'], k)

def block_corners(cv, x, y, bg, n=CELL):
    x0, y0, x1, y1 = x + 1, y + 1, x + n - 2, y + n - 2
    for (cx, cy) in ((x0, y0), (x1, y0), (x0, y1), (x1, y1)): cv.px(cx, cy, bg)

BALL = [".###.", "#####", "#####", "#####", ".###."]
def ball(cv, cx, cy, ghost=False):
    x, y = int(round(cx)) - 2, int(round(cy)) - 2
    if ghost:
        cv.bitmap(x, y, [".###.", "#...#", "#...#", "#...#", ".###."], P['w0']); return
    cv.bitmap(x, y, BALL, P['w3'])
    cv.px(x + 1, y + 1, P['w4']); cv.px(x + 2, y + 1, P['w4']); cv.px(x + 1, y + 2, P['w4'])
    cv.px(x + 3, y + 3, P['w1']); cv.px(x + 2, y + 4, P['w0']); cv.px(x + 3, y + 4, P['w0']); cv.px(x + 4, y + 2, P['w1']); cv.px(x + 4, y + 3, P['w0'])

def wedge(cv, x, y, orient, n=CELL):
    """brass wedge filling half the cell. orient = corner that is solid: 'BL','BR','TL','TR'.
    hypotenuse is the polished bounce face."""
    x0, y0 = x + 1, y + 1
    m = n - 2
    for j in range(m):
        for i in range(m):
            # local coords where solid corner is bottom-left
            ii, jj = i, j
            if orient in ('BR', 'TR'): ii = m - 1 - i
            if orient in ('TL', 'TR'): jj = m - 1 - j
            # solid if below/left of diagonal from (0,0) top-left to (m-1,m-1) bottom-right
            if jj >= ii:
                edge_h = (jj == ii) or (jj == ii + 1)
                outer = ii == 0 or jj == m - 1 or jj == ii
                c = P['g2']
                if jj - ii in (1, 2): c = P['g4']          # polished face
                if jj - ii == 3: c = P['g3']
                if ii <= 1 and jj - ii > 3: c = P['g3']     # left edge light
                if jj >= m - 3 and jj - ii > 3: c = P['g1']  # bottom shade
                if jj == ii or ii == 0 or jj == m - 1: c = P['ink']
                cv.px(x0 + i, y0 + j, c)
    # rivet + chevron on the solid face (in local coords)
    def lp(ii, jj, c):
        i, j = ii, jj
        if orient in ('BR', 'TR'): i = m - 1 - ii
        if orient in ('TL', 'TR'): j = m - 1 - jj
        cv.px(x0 + i, y0 + j, c)
    lp(4, m - 5, P['g5']); lp(5, m - 5, P['g1']); lp(4, m - 4, P['g1'])
    for t in range(3):
        lp(7 + t, m - 8 + t, P['c2'])

def prism(cv, x, y, n=CELL, glow=True):
    """faceted crystal diamond (splits a ball in two)"""
    cx, cy = x + n // 2, y + n // 2
    hw, ht, hb = 6, 8, 8
    if glow:
        for j in range(-9, 10):
            for i in range(-9, 10):
                d = abs(i) / 8.5 + abs(j) / 9.5
                if 1.0 < d < 1.25 and (i + j) % 2 == 0: cv.px(cx + i, cy + j, P['v2'])
    for j in range(-ht, hb + 1):
        w = round(hw * (1 - abs(j) / (ht if j < 0 else hb)))
        for i in range(-w, w + 1):
            if j < -2:
                c = P['v4'] if i < 0 else (P['v3'] if i == 0 else P['t2'])
            elif j <= 0:
                c = P['v3'] if i < 0 else P['t1']
            else:
                c = P['v2'] if i < 0 else P['v1']
            if i == -w or i == w: c = P['ink']
            cv.px(cx + i, cy + j, c)
    cv.px(cx, cy - ht, P['ink']); cv.px(cx, cy + hb, P['ink'])
    # girdle line
    for i in range(-hw + 1, hw):
        cv.px(cx + i, cy - 2, P['v4'] if i < 0 else P['t3'])
    cv.px(cx - 2, cy - 5, P['w4']); cv.px(cx - 3, cy - 4, P['w4'])
    # sparkle
    sx, sy = cx + 5, cy - 7
    for d in (-1, 1): cv.px(sx + d, sy, P['t3']); cv.px(sx, sy + d, P['t3'])
    cv.px(sx, sy, P['w4'])

def pickup(cv, x, y, n=CELL, frame=0):
    """extra-ball pickup: emerald ring with a ball and a plus"""
    cx, cy = x + n // 2, y + n // 2
    for j in range(-8, 9):
        for i in range(-8, 9):
            r = math.hypot(i, j)
            if 6.0 <= r < 7.3: cv.px(cx + i, cy + j, P['e3'] if (j < 0 or i < -3) else P['e2'])
            elif 7.3 <= r < 8.4: cv.px(cx + i, cy + j, P['e0'])
            elif 5.0 <= r < 6.0: cv.px(cx + i, cy + j, P['e1'])
            elif 8.4 <= r < 9.0 and (i + j) % 2 == 0: cv.px(cx + i, cy + j, P['e1'])
    ball(cv, cx, cy)
    # plus badge
    px_, py_ = cx + 5, cy - 6
    for d in (-1, 0, 1):
        cv.px(px_ + d, py_, P['w4']); cv.px(px_, py_ + d, P['w4'])
    for (a, b_) in ((-2, 0), (2, 0), (0, -2), (0, 2), (-1, -1), (1, -1), (-1, 1), (1, 1)):
        cv.px(px_ + a, py_ + b_, P['e0'])

def spark(cv, x, y, big=False, col='g4'):
    cv.px(x, y, P['w4'])
    for d in (-1, 1):
        cv.px(x + d, y, P[col]); cv.px(x, y + d, P[col])
    if big:
        for d in (-2, 2):
            cv.px(x + d, y, P['g2']); cv.px(x, y + d, P['g2'])

def launcher(cv, cx, floor_y, with_ball=True):
    """brass emitter cup sitting on the floor (15 wide); ball rests in it"""
    rows = ["...#.......#...",
            "..#g#.....#G#..",
            ".#gGG#####GGc#.",
            "#gGGGggggGGGcc#",
            "#cccccccccccc0#",
            ".##############"]
    x0, y0 = cx - 7, floor_y - 5
    cmap = {'#': P['ink'], 'g': P['g4'], 'G': P['g2'], 'c': P['c2'], '0': P['c1']}
    for j, r in enumerate(rows):
        for i, ch in enumerate(r):
            if ch in cmap: cv.px(x0 + i, y0 + j, cmap[ch])
    cv.px(x0 + 2, y0 + 3, P['g5'])
    if with_ball: ball(cv, cx, floor_y - 6)

# --------------------------------------------------------------- backdrop
def sky(cv, x0, y0, x1, y1, stops):
    h = y1 - y0 + 1
    for y in range(y0, y1 + 1):
        t = (y - y0) / max(1, h - 1) * (len(stops) - 1)
        i = min(int(t), len(stops) - 2); f = t - i
        a, b = P[stops[i]], P[stops[i + 1]]
        for x in range(x0, x1 + 1):
            cv.a[y, x] = (*(b if f > BAYER4[y % 4, x % 4] else a), 255)

def stars(cv, x0, y0, x1, y1, n, seed=3):
    r = random.Random(seed)
    for _ in range(n):
        x, y = r.randint(x0, x1), r.randint(y0, y1)
        k = r.random()
        if k < .62: cv.px(x, y, P['w0'])
        elif k < .88: cv.px(x, y, P['w2'])
        else:
            cv.px(x, y, P['w4']); [cv.px(x + a, y + b, P['w0']) for a, b in ((-1, 0), (1, 0), (0, -1), (0, 1))]

def moon(cv, cx, cy, r=13):
    for j in range(-r - 6, r + 7):
        for i in range(-r - 6, r + 7):
            d = math.hypot(i, j)
            if r + 1 < d < r + 6 and (i + j) % 2 == 0 and (i * 3 + j) % 4 == 0: cv.px(cx + i, cy + j, P['n4'])
            if d <= r:
                lit = (i + 4) ** 2 + (j + 4) ** 2
                c = P['w3']
                if d > r - 1.2 and (i > 0 or j > 0): c = P['w1']
                if i + j > r * 0.7: c = P['w1'] if (i + j) % 2 else P['w2']
                cv.px(cx + i, cy + j, c)
    for (a, b, s) in ((-4, -2, 2), (3, 4, 3), (5, -5, 1), (-2, 6, 1)):
        for j in range(s):
            for i in range(s):
                cv.px(cx + a + i, cy + b + j, P['w1'])
    cv.px(cx - 6, cy - 7, P['w4']); cv.px(cx - 5, cy - 8, P['w4']); cv.px(cx - 7, cy - 6, P['w4'])

def ridge(cv, x0, x1, base, amp, seed, cfill, crim, step=(6, 18), ybot=None):
    """faceted mountain ridge: straight segments between random peaks; rim-lit on left faces"""
    r = random.Random(seed)
    pts = []
    x = x0 - 10
    while x < x1 + 20:
        pts.append((x, base - r.randint(int(amp * .25), amp)))
        x += r.randint(*step)
    ybot = ybot or H - 1
    for x in range(x0, x1 + 1):
        for k in range(len(pts) - 1):
            if pts[k][0] <= x < pts[k + 1][0]:
                (ax, ay), (bx, by) = pts[k], pts[k + 1]
                y = round(ay + (by - ay) * (x - ax) / (bx - ax))
                cv.rect(x, y, x, ybot, cfill)
                if by < ay: cv.px(x, y, crim); cv.px(x, y + 1, crim) if (x % 2) else None
                else: cv.px(x, y, crim)
                break

def terrace(cv, x0, x1, ytop):
    """stone observatory floor: clean 1px perspective grid (radial + receding lines) with a brass lip"""
    cx = W // 2
    vy = ytop - 70                      # vanishing point above the horizon
    cv.rect(x0, ytop + 2, x1, H - 1, P['q1'])
    # depth shading: lighter toward the viewer (dither)
    for y in range(ytop + 2, H):
        t = (y - ytop) / (H - ytop)
        for x in range(x0, x1 + 1):
            if t * 0.9 > BAYER4[y % 4, x % 4] + 0.25: cv.a[y, x] = (*P['q2'], 255)
    # receding horizontal joints
    z = 1.0
    ys = []
    for k in range(1, 40):
        y = ytop + 2 + round(3 * k + 0.9 * k * k)
        if y >= H: break
        ys.append(y)
        cv.rect(x0, y, x1, y, P['q3'])
    # radial joints from the vanishing point
    for k in range(-30, 31):
        bx = cx + k * 34          # where the line meets the bottom edge
        for y in range(ytop + 3, H):
            f = (y - vy) / (H - 1 - vy)
            x = round(cx + (bx - cx) * f)
            if x0 <= x <= x1: cv.px(x, y, P['q3'])
    # brass lip + studs
    cv.rect(x0, ytop, x1, ytop, P['g3']); cv.rect(x0, ytop + 1, x1, ytop + 1, P['c1'])
    for x in range(x0, x1 + 1, 10): cv.px(x, ytop, P['g5'])

CR = {  # crystal ramps (outline, dark, base, light, hi)
 'cyan': ('ink', 't0', 't1', 't2', 't3'),
 'mag': ('ink', 'm1', 'm2', 'm3', 'm4'),
 'vio': ('ink', 'v1', 'v2', 'v3', 'v4'),
}
def crystal(cv, cx, by, w, h, hue='cyan', glow=True):
    """tall faceted crystal obelisk standing at bottom y=by. w odd. returns tip (x,y)"""
    o, d, b, l, hi = [P[k] for k in CR[hue]]
    hw = w // 2
    tip = int(w * 1.1)
    top = by - h
    if glow:
        rr = w + 8
        gc = P[CR[hue][1]]
        for j in range(-rr, rr + 1):
            for i in range(-rr, rr + 1):
                dd = math.hypot(i * 1.25, j * 0.9)
                t = 1 - dd / rr
                if t > 0 and t * 0.75 > BAYER4[(top + j) % 4, (cx + i) % 4] and (i + j) % 2 == 0:
                    cv.px(cx + i, top + j, gc)
    for y in range(top - tip, by + 1):
        if y < top:
            ww = round(hw * (y - (top - tip)) / tip)
        else:
            ww = hw
        for i in range(-ww, ww + 1):
            f = (i + hw) / max(1, 2 * hw)
            if y < top:
                # tip facets: left bright, right dark, split on the centre line
                c = hi if i < 0 else (l if i == 0 else d)
                if i < 0 and f < 0.25: c = l
            else:
                c = l if f < 0.30 else (b if f < 0.70 else d)
                if 0.30 <= f < 0.40: c = hi
            if i == -ww or i == ww: c = o
            cv.px(cx + i, y, c)
    # faint horizontal fracture lines
    for k, yy in enumerate(range(top + 9, by - 4, 13)):
        for i in range(-hw + 1, hw):
            if (i + k) % 3 == 0: continue
            f = (i + hw) / max(1, 2 * hw)
            cv.px(cx + i, yy, hi if f < 0.30 else (l if f < 0.7 else b))
    cv.px(cx, top - tip, o)
    # inner glints
    cv.px(cx - hw + 2, top + 4, P['w4']); cv.px(cx - hw + 2, top + 5, hi)
    return (cx, top - tip + 2)

def plinth(cv, cx, by, w, h):
    """stepped stone plinth with a brass band; returns top y"""
    x0, x1 = cx - w // 2, cx + w // 2
    cv.rect(x0, by - h, x1, by, P['ink'])
    cv.rect(x0 + 1, by - h + 1, x1 - 1, by - 1, P['q3'])
    cv.rect(x0 + 1, by - h + 1, x0 + 1, by - 1, P['q4'])
    cv.rect(x1 - 2, by - h + 1, x1 - 1, by - 1, P['q2'])
    cv.rect(x0 + 1, by - h + 3, x1 - 1, by - h + 4, P['g2']); cv.rect(x0 + 1, by - h + 3, x1 - 1, by - h + 3, P['g4'])
    cv.rect(x0 + 1, by - h + 5, x1 - 1, by - h + 5, P['g0'])
    for x in range(x0 + 3, x1 - 2, 5): cv.px(x, by - h + 4, P['g5'])
    # cap
    cv.rect(x0 - 2, by - h - 3, x1 + 2, by - h, P['ink'])
    cv.rect(x0 - 1, by - h - 2, x1 + 1, by - h - 1, P['q4'])
    cv.rect(x0 - 1, by - h - 1, x1 + 1, by - h - 1, P['q3'])
    # foot
    cv.rect(x0 - 2, by - 3, x1 + 2, by, P['ink'])
    cv.rect(x0 - 1, by - 2, x1 + 1, by - 1, P['q3'])
    return by - h - 3

def pylon(cv, cx, by, pw, ph, cw, chh, hue):
    t = plinth(cv, cx, by, pw, ph)
    return crystal(cv, cx, t, cw, chh, hue)

def beam(cv, pts, core='w4', edge='t2'):
    """thin light beam ricocheting through points; sparks at contacts"""
    for (ax, ay), (bx, by) in zip(pts, pts[1:]):
        n = max(abs(bx - ax), abs(by - ay))
        for s in range(n + 1):
            x = round(ax + (bx - ax) * s / n); y = round(ay + (by - ay) * s / n)
            if abs(bx - ax) >= abs(by - ay):
                cv.px(x, y - 1, P[edge]); cv.px(x, y + 1, P[edge])
            else:
                cv.px(x - 1, y, P[edge]); cv.px(x + 1, y, P[edge])
        for s in range(n + 1):
            x = round(ax + (bx - ax) * s / n); y = round(ay + (by - ay) * s / n)
            cv.px(x, y, P[core])
    for p in pts[1:-1]:
        spark(cv, p[0], p[1], big=True, col='t3')

# --------------------------------------------------------------- frames / panels (indigo + brass house style)
def panel(cv, x, y, w, h, fill='k1'):
    cv.rect(x, y, x + w - 1, y + h - 1, P['ink'])
    cv.rect(x + 1, y + 1, x + w - 2, y + h - 2, P['g3'])
    cv.rect(x + 2, y + 2, x + w - 3, y + h - 3, P['v1'])
    cv.rect(x + 4, y + 4, x + w - 5, y + h - 5, P['g1'])
    cv.rect(x + 5, y + 5, x + w - 6, y + h - 6, P[fill])
    cv.rect(x + 2, y + 2, x + w - 3, y + 2, P['v2']); cv.rect(x + 2, y + 2, x + 2, y + h - 3, P['v2'])
    cv.rect(x + 2, y + h - 3, x + w - 3, y + h - 3, P['v0']); cv.rect(x + w - 3, y + 2, x + w - 3, y + h - 3, P['v0'])
    for i in range(10, w - 8, 8):
        cv.px(x + i, y + 3, P['t3'] if (i // 8) % 2 else P['g4']); cv.px(x + i, y + h - 4, P['g3'])
    for j in range(10, h - 8, 8):
        cv.px(x + 3, y + j, P['g4']); cv.px(x + w - 4, y + j, P['g3'])
    cv.rect(x + 5, y + 5, x + w - 6, y + 5, P['k0']); cv.rect(x + 5, y + 5, x + 5, y + h - 6, P['k0'])
    for (cx, cy) in [(x + 3, y + 3), (x + w - 4, y + 3), (x + 3, y + h - 4), (x + w - 4, y + h - 4)]:
        cv.px(cx, cy, P['m4'])
    for (cx, cy) in [(x, y), (x + w - 1, y), (x, y + h - 1), (x + w - 1, y + h - 1)]:
        cv.px(cx, cy, CLEAR)

def ribbon(cv, x, y, w, label, tcol='g4', h=14, col='v1'):
    """banner with swallow-tail ends folded behind"""
    mid = (h - 1) / 2
    for s in (0, 1):
        for j in range(3, h + 2):
            yy = y + j
            for i in range(9):
                notch = 3 - abs(j - 3 - (h - 1) / 2) * 0.6
                outer = i if s == 0 else 8 - i
                if outer < notch: continue
                xx = x - 8 + i if s == 0 else x + w - 1 + i
                edge = (j == 3 or j == h + 1 or outer < notch + 1)
                cv.px(xx, yy, P['ink'] if edge else (P['v0'] if j > h - 1 else P['x2']))
    cv.rect(x, y, x + w - 1, y + h - 1, P['ink'])
    cv.rect(x + 1, y + 1, x + w - 2, y + h - 2, P['g2'])
    cv.rect(x + 1, y + 1, x + w - 2, y + 1, P['g4'])
    cv.rect(x + 2, y + 2, x + w - 3, y + h - 3, P[col])
    cv.rect(x + 2, y + 2, x + w - 3, y + 2, P['v2']); cv.rect(x + 2, y + h - 3, x + w - 3, y + h - 3, P['v0'])
    text_c(cv, x + w // 2, y + (h - 8) // 2, label, P[tcol], shadow=P['ink'])

def plaque(cv, x, y, w, h):
    cv.rect(x, y, x + w - 1, y + h - 1, P['ink'])
    cv.rect(x + 1, y + 1, x + w - 2, y + h - 2, P['g2'])
    cv.rect(x + 2, y + 2, x + w - 3, y + h - 3, P['v1'])
    cv.rect(x + 2, y + 2, x + w - 3, y + 2, P['v2']); cv.rect(x + 2, y + h - 3, x + w - 3, y + h - 3, P['v0'])

def divider(cv, x0, x1, y):
    cv.rect(x0, y, x1, y, P['g1']); cv.rect(x0, y + 1, x1, y + 1, P['k0'])
    mid = (x0 + x1) // 2
    for (a, b, c) in ((0, -1, 't3'), (-1, 0, 't2'), (0, 0, 'w4'), (1, 0, 't2'), (0, 1, 't2')): cv.px(mid + a, y + b, P[c])

def arrow(cv, x, y, d, c, sh=None):
    A = {'L': ["...#...", "..##...", ".######", "#######", ".######", "..##...", "...#..."],
         'R': ["...#...", "...##..", "######.", "#######", "######.", "...##..", "...#..."],
         'U': ["...#...", "..###..", ".#####.", "#######", "..###..", "..###..", "..###.."],
         'D': ["..###..", "..###..", "..###..", "#######", ".#####.", "..###..", "...#..."]}
    if sh: cv.bitmap(x + 1, y + 1, A[d], sh)
    cv.bitmap(x, y, A[d], c)

def keycap(cv, x, y, label=None, arrow_dir=None, minw=15, h=15):
    w = max(minw, (len(label) * 8 + 8) if label else minw)
    cv.rect(x, y, x + w - 1, y + h - 1, P['ink'])
    cv.rect(x + 1, y + 1, x + w - 2, y + h - 3, P['w3'])
    cv.rect(x + 1, y + h - 2, x + w - 2, y + h - 2, P['w0'])
    cv.rect(x + 1, y + 1, x + w - 2, y + 1, P['w4'])
    cv.rect(x + w - 2, y + 2, x + w - 2, y + h - 3, P['w1'])
    cv.px(x, y, CLEAR); cv.px(x + w - 1, y, CLEAR)
    if label: text(cv, x + (w - len(label) * 8) // 2 + 1, y + 3, label, P['v1'])
    else: arrow(cv, x + (w - 7) // 2, y + 3, arrow_dir, P['v1'])
    return w

def well_frame(cv, fx, fy, fw, fh, th=9, cell=CELL, danger_y=None):
    """ornate brass well frame with jewel studs on the cell grid"""
    x1, y1 = fx + fw - 1, fy + fh - 1
    # concentric bands
    bands = ['ink', 'g4', 'g2', 'g1', 'c1', 'c2', 'g1', 'g3', 'ink']
    for k, c in enumerate(bands):
        cv.frame(fx + k, fy + k, x1 - k, y1 - k, P[c])
    # shade right/bottom bevel
    for k in (1, 2):
        cv.rect(x1 - k, fy + k, x1 - k, y1 - k, P['g1'] if k == 1 else P['g0'])
        cv.rect(fx + k, y1 - k, x1 - k, y1 - k, P['g1'] if k == 1 else P['g0'])
    cv.rect(fx + 7, fy + 7, fx + 7, y1 - 7, P['g4']); cv.rect(fx + 7, fy + 7, x1 - 7, fy + 7, P['g4'])
    # jewel studs in the copper channel at every cell line
    wx, wy = fx + th, fy + th
    def stud(x, y, gem):
        cv.px(x, y - 1, P['ink']); cv.px(x, y + 1, P['ink']); cv.px(x - 1, y, P['ink']); cv.px(x + 1, y, P['ink'])
        cv.px(x, y, P[gem])
    gems = ['t3', 'm3']
    k = 0
    for gx in range(wx + cell, x1 - th, cell):
        stud(gx, fy + 4, gems[k % 2]); stud(gx, y1 - 4, gems[k % 2]); k += 1
    k = 0
    for gy in range(wy + cell, y1 - th, cell):
        stud(fx + 4, gy, gems[k % 2]); stud(x1 - 4, gy, gems[k % 2]); k += 1
    # corner bosses
    for (bx, by) in ((fx - 2, fy - 2), (x1 - 10, fy - 2), (fx - 2, y1 - 10), (x1 - 10, y1 - 10)):
        cv.rect(bx, by, bx + 12, by + 12, P['ink'])
        cv.rect(bx + 1, by + 1, bx + 11, by + 11, P['g2'])
        cv.rect(bx + 1, by + 1, bx + 11, by + 1, P['g4']); cv.rect(bx + 1, by + 1, bx + 1, by + 11, P['g4'])
        cv.rect(bx + 1, by + 11, bx + 11, by + 11, P['g0']); cv.rect(bx + 11, by + 1, bx + 11, by + 11, P['g0'])
        cv.rect(bx + 3, by + 3, bx + 9, by + 9, P['ink'])
        for j in range(5):
            for i in range(5):
                if abs(i - 2) + abs(j - 2) <= 2:
                    c = P['m4'] if (i < 2 and j < 3) else (P['m3'] if i + j < 5 else P['m1'])
                    cv.px(bx + 4 + i, by + 4 + j, c)
                else:
                    cv.px(bx + 4 + i, by + 4 + j, P['m0'])
    # crest: small crystal finial on top centre
    cx = fx + fw // 2
    cv.rect(cx - 12, fy - 3, cx + 12, fy + 1, P['ink'])
    cv.rect(cx - 11, fy - 2, cx + 11, fy, P['g3']); cv.rect(cx - 11, fy, cx + 11, fy, P['g1'])
    crystal(cv, cx, fy - 3, 7, 4, 'vio', glow=False)
    # danger notches
    if danger_y is not None:
        for (nx, d) in ((fx + th - 1, -1), (x1 - th + 1, 1)):
            for t in range(4):
                cv.px(nx + d * t, danger_y, P['r4'] if t < 3 else P['r2'])
                cv.px(nx + d * t, danger_y + 1, P['r1'])

def well_interior(cv, wx, wy, cols, rows, cell=CELL, danger_row=None):
    cv.rect(wx, wy, wx + cols * cell - 1, wy + rows * cell - 1, P['k1'])
    # faint glow from the floor up (dither)
    for y in range(wy, wy + rows * cell):
        t = (y - wy) / (rows * cell)
        for x in range(wx, wx + cols * cell):
            if t > 0.55 and (t - 0.55) * 1.6 > BAYER4[y % 4, x % 4]: cv.a[y, x] = (*P['k2'], 255)
            if t < 0.12 and (0.12 - t) * 5 > BAYER4[y % 4, x % 4]: cv.a[y, x] = (*P['k0'], 255)
    for j in range(1, rows):
        for i in range(1, cols):
            cv.px(wx + i * cell, wy + j * cell, P['k3'])
            cv.px(wx + i * cell - 1, wy + j * cell, P['k2']); cv.px(wx + i * cell + 1, wy + j * cell, P['k2'])
    if danger_row is not None:
        y = wy + danger_row * cell
        for x in range(wx, wx + cols * cell, 4):
            cv.px(x, y, P['r2']); cv.px(x + 1, y, P['r1'])
    # floor lip
    yb = wy + rows * cell - 1
    cv.rect(wx, yb, wx + cols * cell - 1, yb, P['g1'])

# --------------------------------------------------------------- logo
LOGO = {
 'R': ["######.", "#######", "##...##", "##..###", "######.", "##.###.", "##..###", "##...##"],
 'I': ["######", "######", "..##..", "..##..", "..##..", "..##..", "######", "######"],
 'C': [".######", "#######", "##.....", "##.....", "##.....", "##.....", "#######", ".######"],
 'H': ["##...##", "##...##", "##...##", "#######", "#######", "##...##", "##...##", "##...##"],
 'E': ["#######", "#######", "##.....", "######.", "######.", "##.....", "#######", "#######"],
 'T': ["########", "########", "...##...", "...##...", "...##...", "...##...", "...##...", "...##..."],
}
LOGO_RAMP = [(0.00, 'g5'), (0.10, 'g4'), (0.30, 'g3'), (0.47, 'g1'), (0.53, 'c4'), (0.62, 'c3'), (0.80, 'c2'), (0.93, 'c1')]

def logo(k=5, gap=6, ball_o=True):
    """RICOCHET: chamfered chunky letters, gold-to-copper sunset fill, outlined, purple extrusion.
    The O is the game's ball; a dotted ricochet skips across the letter tops."""
    word = 'RICOCHET'
    widths = []
    for ch in word:
        widths.append(8 * k if ch == 'O' else len(LOGO[ch][0]) * k)
    tw = sum(widths) + gap * (len(word) - 1)
    lh = 8 * k
    ext = 5
    top_pad = 22
    cw, chh = tw + ext + 16, lh + ext + top_pad + 4
    mask = np.zeros((chh, cw), bool)
    kind = np.zeros((chh, cw), np.int8)   # 1 letter, 2 ball
    ox, oy = 4, top_pad
    x = ox
    ball_c = None
    tops = []
    for ch, wd in zip(word, widths):
        if ch == 'O':
            r = lh / 2
            cx, cy = x + wd / 2 - 0.5, oy + r - 0.5
            for j in range(lh):
                for i in range(wd):
                    if math.hypot(i - wd / 2 + 0.5, j - r + 0.5) <= r - 0.2:
                        mask[oy + j, x + i] = True; kind[oy + j, x + i] = 2
            ball_c = (cx, cy, r)
            tops.append((x + wd // 2, oy - 1))
        else:
            g = LOGO[ch]
            gw = len(g[0])
            for gj in range(8):
                for gi in range(gw):
                    if g[gj][gi] == '#':
                        mask[oy + gj * k: oy + gj * k + k, x + gi * k: x + gi * k + k] = True
                        kind[oy + gj * k: oy + gj * k + k, x + gi * k: x + gi * k + k] = 1
            # chamfer convex corners (2px)
            def filled(a, b):
                return 0 <= a < gw and 0 <= b < 8 and g[b][a] == '#'
            for gj in range(8):
                for gi in range(gw):
                    if g[gj][gi] != '#': continue
                    for (dx, dy) in ((-1, -1), (1, -1), (-1, 1), (1, 1)):
                        if not filled(gi + dx, gj) and not filled(gi, gj + dy) and not filled(gi + dx, gj + dy):
                            px0 = x + gi * k + (0 if dx < 0 else k - 1)
                            py0 = oy + gj * k + (0 if dy < 0 else k - 1)
                            for t in range(2):
                                for u in range(2 - t):
                                    mask[py0 - dy * t, px0 - dx * u] = False; kind[py0 - dy * t, px0 - dx * u] = 0
            tops.append((x + wd // 2, oy - 1))
        x += wd + gap
    cv = Canvas(cw, chh)
    # extrusion (drawn first)
    ys, xs = np.nonzero(mask)
    for e in range(ext, 0, -1):
        col = P['x0'] if e >= ext - 1 else P['x1']
        for yy, xx in zip(ys, xs):
            cv.px(xx + e, yy + e, col)
    # outline around letter+extrusion
    solid = cv.a[:, :, 3] > 0
    solid |= mask
    out = np.zeros_like(solid)
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            out |= np.roll(np.roll(solid, dy, 0), dx, 1)
    out &= ~solid
    cv.a[out] = (*P['ink'], 255)
    # extrusion side highlight (just below letter edges)
    # fill letters
    for yy, xx in zip(ys, xs):
        if kind[yy, xx] == 1:
            t = (yy - oy) / (lh - 1)
            c = LOGO_RAMP[0][1]
            for (tt, cc) in LOGO_RAMP:
                if t >= tt: c = cc
            # dither one step at band edges
            for bi in range(1, len(LOGO_RAMP)):
                tt = LOGO_RAMP[bi][0]
                if 0 < t - tt < 0.035 and BAYER4[yy % 4, xx % 4] > 0.5 and 'g1' not in (LOGO_RAMP[bi][1], LOGO_RAMP[bi - 1][1]): c = LOGO_RAMP[bi - 1][1]
            cv.px(xx, yy, P[c])
        else:
            cx, cy, r = ball_c
            i, j = (xx - cx) / r, (yy - cy) / r
            z = math.sqrt(max(0.0, 1 - i * i - j * j))
            lam = -0.55 * i - 0.6 * j + 0.58 * z
            dth = BAYER4[yy % 4, xx % 4] * 0.08
            if lam + dth > 0.93: c = 'w4'
            elif lam + dth > 0.62: c = 'w3'
            elif lam + dth > 0.30: c = 'w2'
            elif lam + dth > 0.02: c = 'w1'
            else: c = 'w0'
            if math.hypot(i, j) > 0.93 and (i + j) > 0.2: c = 'v3' if c in ('w1', 'w0') else c
            cv.px(xx, yy, P[c])
    # letter edge light: top edge pixels brighter, left edge too (upper half)
    for yy, xx in zip(ys, xs):
        if kind[yy, xx] != 1: continue
        if not mask[yy - 1, xx] and (yy - oy) < lh * 0.47: cv.px(xx, yy, P['w4'] if (yy - oy) < 3 else P['g5'])
        elif not mask[yy, xx - 1] and (yy - oy) < lh * 0.45: cv.px(xx, yy, P['g5'])
        elif not mask[yy, xx - 1] and (yy - oy) > lh * 0.53: cv.px(xx, yy, P['c4'])
        if not mask[yy + 1, xx] and (yy - oy) > lh * 0.5: cv.px(xx, yy, P['c0'])
        elif not mask[yy, xx + 1] and (yy - oy) > lh * 0.53: cv.px(xx, yy, P['c1'])
    # ball specular + rim
    cx, cy, r = ball_c
    gx, gy = round(cx - r * 0.42), round(cy - r * 0.5)
    for (a, b) in ((0, 0), (1, 0), (0, 1), (1, 1), (2, 0), (0, 2)):
        cv.px(gx + a, gy + b, P['w4'])
    # ricochet trail: dotted zigzag skipping across letter tops, ending in a flying ball
    yb = oy - 1
    peak = oy - 15
    contacts = [tops[1], tops[3], tops[5]]      # I, O(ball top), H
    start = (ox - 2, peak + 4)
    pts = [start]
    for c in contacts:
        pts.append((c[0], yb))
    end = (cw - 10, peak - 3)
    # build polyline with apexes between contacts
    poly = [start]
    for i, c in enumerate(contacts):
        poly.append((c[0], yb))
        if i < len(contacts) - 1:
            nx = contacts[i + 1][0]
            poly.append(((c[0] + nx) // 2, peak))
    poly.append(end)
    dots = []
    for (ax, ay), (bx, by) in zip(poly, poly[1:]):
        n = max(abs(bx - ax), abs(by - ay))
        for s in range(0, n, 1):
            dots.append((ax + (bx - ax) * s / n, ay + (by - ay) * s / n))
    step = 7
    for i in range(0, len(dots), step):
        dx, dy = dots[i]
        f = i / len(dots)
        x_, y_ = round(dx), round(dy)
        if f < 0.35:
            cv.px(x_, y_, P['w0'])
        elif f < 0.7:
            cv.rect(x_, y_, x_ + 1, y_ + 1, P['w1'])
        else:
            cv.bitmap(x_ - 1, y_ - 1, [".#.", "###", ".#."], P['w2']); cv.px(x_, y_, P['w3'])
    for c in contacts:
        sx, sy = c[0], yb - 2
        cv.px(sx, sy, P['w4']); cv.px(sx - 2, sy, P['t3']); cv.px(sx + 2, sy, P['t3']); cv.px(sx, sy - 2, P['t3'])
        cv.px(sx - 1, sy - 1, P['t2']); cv.px(sx + 1, sy - 1, P['t2'])
    # flying ball at the end (7px) with outline
    ex, ey = end
    fb = [".###.", "#####", "#####", "#####", ".###."]
    cv.bitmap(ex - 3, ey - 3, [".#####.", "#######", "#######", "#######", "#######", "#######", ".#####."], P['ink'])
    cv.bitmap(ex - 2, ey - 2, fb, P['w3']); cv.px(ex - 1, ey - 1, P['w4']); cv.px(ex, ey - 1, P['w4']); cv.px(ex + 1, ey + 1, P['w1'])
    return cv
