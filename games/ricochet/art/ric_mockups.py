"""Compose the RICOCHET review mockups (640x360 art -> 1280x720 x2, 1920x1080 x3)."""
import sys, os, math, random
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ric_gfx import *

OUT = '/workspace/ricochet/mockups/'
ART = OUT + 'art640/'
os.makedirs(ART, exist_ok=True)

# ---------------------------------------------------------------- well layout (art units)
COLS, ROWS = 9, 15            # 9 x 15 cells of 20; row 14 = launch row (wall entering it = game over)
TH = 9
FW, FH = COLS * CELL + 2 * TH, ROWS * CELL + 2 * TH        # 198 x 318
FX, FY = (W - FW) // 2, (H - FH) // 2                      # 241, 21
WX, WY = FX + TH, FY + TH                                  # 250, 30
FLOOR = WY + ROWS * CELL - 1                               # 329
DANGER_ROW = ROWS - 1
BALLS = 38

# ---------------------------------------------------------------- backdrops
def night(cv, horizon=300):
    sky(cv, 0, 0, W - 1, horizon, ['n0', 'n0', 'n1', 'n2', 'n3', 'n4', 'd1'])
    stars(cv, 0, 0, W - 1, horizon - 60, 170, seed=21)
    ridge(cv, 0, W - 1, horizon - 8, 46, 5, P['n3'], P['n5'], step=(10, 26), ybot=horizon)
    ridge(cv, 0, W - 1, horizon - 2, 24, 9, P['n2'], P['n4'], step=(6, 16), ybot=horizon)
    terrace(cv, 0, W - 1, horizon)

def side_scenery(cv, horizon):
    """crystal pylons either side of the well with a beam ricocheting between their tips"""
    moon(cv, 74, 54)
    # left group
    tA = pylon(cv, 46, 348, 26, 18, 11, 70, 'mag')
    tB = pylon(cv, 118, 340, 22, 12, 9, 40, 'cyan')
    tC = pylon(cv, 190, 352, 24, 26, 9, 92, 'vio')
    # right group
    tD = pylon(cv, 452, 352, 24, 26, 9, 92, 'cyan')
    tE = pylon(cv, 524, 340, 22, 12, 9, 46, 'vio')
    tF = pylon(cv, 596, 348, 26, 18, 11, 74, 'mag')
    beam(cv, [(0, 150), tA, tB, tC, (FX - 6, tC[1] - 40)])
    beam(cv, [(FX + FW + 5, tD[1] - 46), tD, tE, tF, (W - 1, 126)])

def scene_play(with_well=True):
    cv = Canvas(W, H)
    night(cv, horizon=300)
    side_scenery(cv, 300)
    well_frame(cv, FX, FY, FW, FH, TH, danger_y=WY + DANGER_ROW * CELL)
    well_interior(cv, WX, WY, COLS, ROWS, danger_row=DANGER_ROW)
    return cv

# ---------------------------------------------------------------- the mid-game wall
# tokens: number = block HP, '.' empty, 'P' prism, '+' extra ball, 'W<corner>' wedge (solid corner)
WALL = [
    "41 . 57 . 63 . 38",
    ". 29 . 75 . 44 .",
    "22 31 . 18 26 . .",          # drifting row: shown slid half a cell right
    "33 WTL . P . WTR 52",
    "27 . . . + . 19",
    "24 . . . . . 21",
    ". 12 . . . 9 .",
]
DRIFT_ROW, DRIFT_DX = 2, 10

def wall_cells(wall=None):
    out = []
    for r, line in enumerate(wall or WALL):
        for c, t in enumerate(line.split()):
            if t == '.': continue
            x = WX + c * CELL + (DRIFT_DX if r == DRIFT_ROW else 0)
            y = WY + r * CELL
            out.append((t, x, y))
    return out

def draw_wall(cv, wall=None):
    for (t, x, y) in wall_cells(wall):
        if t == 'P': prism(cv, x, y)
        elif t == '+': pickup(cv, x, y)
        elif t.startswith('W'): wedge(cv, x, y, t[1:])
        else: block(cv, x, y, int(t), BALLS)
    # drift chevrons in the gap the row left behind
    y = WY + DRIFT_ROW * CELL + CELL // 2
    for k in range(2):
        x = WX + 1 + k * 4
        for d in range(-2, 3):
            cv.px(x + (2 - abs(d)), y + d, P['t1'] if k == 0 else P['t2'])

# ---------------------------------------------------------------- tiny ricochet sim for a believable swarm
R = 2.5
def solids():
    s = []
    for (t, x, y) in wall_cells():
        if t in ('P', '+'): continue
        s.append((t, x + 1, y + 1, x + CELL - 2, y + CELL - 2))
    return s

def inside(t, x0, y0, x1, y1, px, py):
    if not (x0 <= px <= x1 and y0 <= py <= y1): return False
    if not t.startswith('W'): return True
    m = x1 - x0
    lx, ly = px - x0, py - y0
    o = t[1:]
    if o == 'TL': return lx + ly <= m
    if o == 'TR': return (m - lx) + ly <= m
    if o == 'BL': return lx + (m - ly) <= m
    if o == 'BR': return (m - lx) + (m - ly) <= m

def simulate(x, y, ang_deg, length, split_at_prism=True, max_bounce=60):
    vx, vy = math.cos(math.radians(ang_deg)), -math.sin(math.radians(ang_deg))
    S = solids()
    prisms = [(x_ + CELL / 2, y_ + CELL / 2) for (t, x_, y_) in wall_cells() if t == 'P']
    pts = [(x, y)]; contacts = []; split = None
    dist = 0.0; step = 0.25; it = 0
    while dist < length and it < 40000:
        it += 1
        nx, ny = x + vx * step, y + vy * step
        bounced = False
        if nx < WX + R or nx > WX + COLS * CELL - 1 - R: vx = -vx; bounced = True; contacts.append((nx, ny, 'wall'))
        if ny < WY + R: vy = -vy; bounced = True; contacts.append((nx, ny, 'wall'))
        if ny > FLOOR - R: break
        if not bounced:
            for (t, x0, y0, x1, y1) in S:
                probe = [(nx + R * math.cos(a), ny + R * math.sin(a)) for a in [k * math.pi / 4 for k in range(8)]]
                if any(inside(t, x0, y0, x1, y1, px, py) for px, py in probe):
                    if t.startswith('W'):
                        o = t[1:]
                        # diagonal face normal
                        n = {'TL': (1, 1), 'BR': (-1, -1), 'TR': (-1, 1), 'BL': (1, -1)}[o]
                        nl = math.sqrt(2); nxn, nyn = n[0] / nl, n[1] / nl
                        d = vx * nxn + vy * nyn
                        if d < 0: vx, vy = vx - 2 * d * nxn, vy - 2 * d * nyn
                        else:
                            if x < x0 or x > x1: vx = -vx
                            else: vy = -vy
                    else:
                        if x < x0 - R + 0.5 or x > x1 + R - 0.5: vx = -vx
                        else: vy = -vy
                    contacts.append((nx, ny, t)); bounced = True
                    break
        if bounced:
            pts.append((x, y))
            x, y = x + vx * step, y + vy * step; dist += step
            continue
        x, y = nx, ny; dist += step
        if split_at_prism and split is None:
            for (pcx, pcy) in prisms:
                if math.hypot(x - pcx, y - pcy) < 6: split = (x, y, dist, vx, vy)
        pts.append((x, y))
    return pts, contacts, split

def resample(pts, spacing):
    """positions along a polyline every `spacing` px from the END backwards (lead ball first)"""
    acc = [0.0]
    for (ax, ay), (bx, by) in zip(pts, pts[1:]): acc.append(acc[-1] + math.hypot(bx - ax, by - ay))
    return acc

def point_at(pts, acc, d):
    if d <= 0: return pts[0]
    lo, hi = 0, len(acc) - 1
    while lo < hi:
        mid = (lo + hi) // 2
        if acc[mid] < d: lo = mid + 1
        else: hi = mid
    return pts[lo]

LAUNCH_X = WX + 47
AIM = 28.0
LEAD, GAP = 600, 18

def play_scene(state='flight'):
    cv = scene_play()
    draw_wall(cv)
    if state == 'flight':
        lx, ly = LAUNCH_X, FLOOR - 6
        main, contacts, split = simulate(lx, ly, AIM, LEAD)
        acc = resample(main, 1)
        total = acc[-1]
        n_fly = 33
        gap = GAP
        lead = total
        drawn = []
        for i in range(n_fly):
            d = lead - i * gap
            if d < 9: break
            drawn.append(point_at(main, acc, d))
        n_left = BALLS - len(drawn)
        # prism split: the balls past the prism also travel a second branch
        branch = []
        if split:
            sx, sy, sd, vx, vy = split
            a = math.degrees(math.atan2(-vy, vx)) + 32
            bpts, bcon, _ = simulate(sx, sy, a, total - sd, split_at_prism=False)
            bacc = resample(bpts, 1)
            for i in range(n_fly):
                d = lead - i * gap - sd
                if d < 3: break
                if d > bacc[-1]: continue
                branch.append(point_at(bpts, bacc, d))
            contacts += bcon[-2:]
        for (x, y) in drawn + branch: ball(cv, x, y)
        # contact sparks: last few block contacts
        bc = [c for c in contacts if c[2] not in ('wall',)]
        for (x, y, t) in bc[-2:]:
            spark(cv, round(x), round(y))
        launcher(cv, lx, FLOOR)
        lab = 'x' + str(max(0, n_left))
    else:
        lx = LAUNCH_X
        launcher(cv, lx, FLOOR)
        aim_line(cv, lx, FLOOR - 6, AIM + 9)
        lab = 'x' + str(BALLS)
    # ball count by the launcher (art digits, 4x7)
    tx = lx + 10
    digits(cv, tx, FLOOR - 9, lab, P['g4'], P['ink'])
    return cv

def aim_line(cv, x, y, ang):
    vx, vy = math.cos(math.radians(ang)), -math.sin(math.radians(ang))
    d = 0; seg = 0; t = 0
    hit = False
    while seg < 2 and d < 420:
        x += vx; y += vy; d += 1
        if x < WX + R or x > WX + COLS * CELL - 1 - R:
            vx = -vx; seg += 1; spark(cv, round(x), round(y), col='t3'); t = 0; continue
        blocked = any(inside(tt, x0, y0, x1, y1, x, y) for (tt, x0, y0, x1, y1) in solids())
        if blocked:
            break
        if seg == 1 and t > 60: break
        t += 1
        if d % 5 == 0:
            c = P['g4'] if seg == 0 else P['t2']
            cv.px(round(x), round(y), c)
            if seg == 0: cv.px(round(x) + 1, round(y), P['g2'])
    ball(cv, x, y, ghost=True)

# ---------------------------------------------------------------- dim (pause / dialogs), same recipe as Tetris
def dim_all(cv, x0=0, y0=0, x1=W - 1, y1=H - 1):
    a = cv.a[y0:y1 + 1, x0:x1 + 1].astype(int)
    yy, xx = np.mgrid[y0:y1 + 1, x0:x1 + 1]
    chk = (xx + yy) % 2 == 0
    f1 = np.array([38, 38, 45]); f2 = np.array([72, 72, 78])
    rgb = a[:, :, :3]
    rgb = np.where(chk[:, :, None], rgb * f1 // 100, rgb * f2 // 100)
    cv.a[y0:y1 + 1, x0:x1 + 1, :3] = rgb.astype(np.uint8)

# ---------------------------------------------------------------- title
TAGLINE = 'MMCORE EDITION'
MX, MY, MW, MH = 372, 104, 236, 146
PX, PY, PW_, PH_ = 372, 258, 236, 40

def title_scene(hero=False):
    cv = Canvas(W, H)
    night(cv, horizon=300)
    moon(cv, 590, 44, r=11)
    # hero: the prism shrine on the left
    cx = 170
    # stepped base
    for k, (w, h) in enumerate([(200, 10), (160, 10), (120, 10)]):
        by = 338 - k * 10
        x0, x1 = cx - w // 2, cx + w // 2
        cv.rect(x0, by - h, x1, by, P['ink'])
        cv.rect(x0 + 1, by - h + 1, x1 - 1, by - 1, P['q3'])
        cv.rect(x0 + 1, by - h + 1, x1 - 1, by - h + 1, P['q4'])
        cv.rect(x0 + 1, by - 2, x1 - 1, by - 1, P['q2'])
        for x in range(x0 + 6, x1 - 4, 12):
            cv.rect(x, by - h + 3, x + 5, by - 3, P['q2']); cv.rect(x, by - h + 3, x + 5, by - h + 3, P['g2'])
    t0 = pylon(cv, cx, 308, 44, 30, 27, 110, 'cyan')
    tl = pylon(cv, cx - 78, 318, 22, 16, 11, 58, 'mag')
    tr = pylon(cv, cx + 78, 318, 22, 16, 11, 64, 'vio')
    tfl = pylon(cv, 28, 340, 20, 14, 9, 40, 'vio')
    tfr = pylon(cv, 620, 344, 24, 30, 9, 120, 'mag')
    if hero:
        beam(cv, [(0, 168), tfl, tl, t0, tr, tfr])
    else:
        beam(cv, [(0, 168), tfl, tl, t0, tr, (MX - 3, 150)])
        lg = logo()
        cv.paste(lg, (W - lg.w) // 2, 2)
        rw = text_w(TAGLINE) + 24
        ribbon(cv, (W - rw) // 2, 77, rw, TAGLINE)
        panel(cv, MX, MY, MW, MH)
        panel(cv, PX, PY, PW_, PH_)
    return cv

def pill(cv, x, y, w, h, s, sel, col):
    if sel:
        cv.rect(x, y, x + w - 1, y + h - 1, P['ink']); cv.rect(x + 1, y + 1, x + w - 2, y + h - 2, P['g3'])
        cv.rect(x + 2, y + 2, x + w - 3, y + h - 3, P['v1']); cv.rect(x + 2, y + 2, x + w - 3, y + 2, P['v2']); cv.rect(x + 2, y + h - 3, x + w - 3, y + h - 3, P['v0'])
        text_c(cv, x + w // 2, y + 4, s, P[col], shadow=P['ink'])
    else:
        cv.rect(x, y, x + w - 1, y + h - 1, P['ink']); cv.rect(x + 1, y + 1, x + w - 2, y + h - 2, P['g0'])
        cv.rect(x + 2, y + 2, x + w - 3, y + h - 3, P['k0'])
        text_c(cv, x + w // 2, y + 4, s, P['w0'])
    for (cx, cy) in ((x, y), (x + w - 1, y), (x, y + h - 1), (x + w - 1, y + h - 1)): cv.px(cx, cy, CLEAR)

def title_menu(level='MEDIUM', sel=0):
    cv = title_scene()
    mx, my = MX, MY
    def item(i, y, s):
        on = sel == i
        if on: ball(cv, mx + 22, y + 3)
        text(cv, mx + 34, y, s, P['g4'] if on else P['w3'], shadow=P['ink'])
    item(0, my + 16, 'START GAME')
    item(1, my + 38, 'DIFFICULTY')
    for i, (nm, col) in enumerate([('EASY', 'e3'), ('MEDIUM', 'g4'), ('HARD', 'r5')]):
        pill(cv, mx + 14 + i * 70, my + 54, 66, 16, nm, nm == level, col)
    hint = {'EASY': 'MORE PRISMS, SOFTER WALL', 'MEDIUM': 'HP GROWS WITH YOUR SWARM', 'HARD': 'FEWER PRISMS, HOT WALL'}[level]
    text_c(cv, mx + MW // 2, my + 77, hint, P['w1'])
    item(2, my + 100, 'HIGH SCORES')
    item(3, my + 122, 'QUIT')
    text_c(cv, PX + PW_ // 2, PY + 10, 'PRESS ENTER TO START', P['g4'], shadow=P['ink'])
    text_c(cv, PX + PW_ // 2, PY + 24, 'BEST MEDIUM 12345 AAA', P['w1'])
    return cv

# ---------------------------------------------------------------- pause
def pause_screen():
    cv = play_scene('flight')
    dim_all(cv)
    dw, dh = 300, 196
    dx, dy = (W - dw) // 2, (H - dh) // 2
    panel(cv, dx, dy, dw, dh)
    rw = 120
    ribbon(cv, dx + (dw - rw) // 2, dy + 12, rw, 'PAUSED')
    rows = [
        (['L', 'R'], 'AIM LEFT / RIGHT'),
        (['U', 'D'], 'FINE AIM'),
        (['SPACE', 'ENTER'], 'FIRE THE SWARM'),
        (['P', 'ESC'], 'PAUSE / RESUME'),
        (['Q'], 'QUIT TO TITLE'),
    ]
    y = dy + 38
    for keys, act in rows:
        x = dx + 18
        for k in keys:
            w = keycap(cv, x, y, arrow_dir=k) if (len(k) == 1 and k in 'LRUD') else keycap(cv, x, y, label=k)
            x += w + 4
        text(cv, dx + 138, y + 4, act, P['w3'], shadow=P['ink'])
        y += 22
    divider(cv, dx + 24, dx + dw - 25, dy + dh - 40)
    text_c(cv, dx + dw // 2, dy + dh - 28, 'P OR ESC TO CONTINUE', P['t3'], shadow=P['ink'])
    return cv

# ---------------------------------------------------------------- game over / name entry
def dead_scene():
    cv = scene_play()
    # the wall has reached the launch row
    dead = WALL[:2] + [". 22 31 . 18 26 ."] + WALL[3:] + [
        "36 . 48 . 55 . 42", "49 61 . 70 . 58 44", ". 66 72 . 81 . 52", "57 . 64 77 . 69 .",
        "61 80 . 74 92 . 66", "70 . 85 . 77 88 71", "84 79 . 96 . 81 90", ". 92 88 . 99 . 86"]
    draw_wall(cv, dead)
    launcher(cv, WX + 87, FLOOR)
    return cv

def name_entry():
    cv = dead_scene()
    dim_all(cv)
    dw, dh = 290, 200
    dx, dy = (W - dw) // 2, (H - dh) // 2
    panel(cv, dx, dy, dw, dh)
    rw = 170
    ribbon(cv, dx + (dw - rw) // 2, dy + 12, rw, 'NEW HIGH SCORE!')
    text_c(cv, dx + dw // 2, dy + 34, 'MEDIUM  RANK 1', P['g4'], shadow=P['ink'])
    for i, (n, v) in enumerate([('SCORE', '12345'), ('LEVEL', '87'), ('BALLS', '64')]):
        yy = dy + 54 + i * 14
        text(cv, dx + 40, yy, n, P['g3'], shadow=P['ink'])
        text(cv, dx + dw - 40 - len(v) * 8, yy, v, P['w3'], shadow=P['ink'])
    divider(cv, dx + 24, dx + dw - 25, dy + 100)
    text_c(cv, dx + dw // 2, dy + 110, 'ENTER YOUR NAME', P['w1'])
    name = 'AAA'
    sx = dx + (dw - 8 * 22) // 2 + 2
    for i in range(8):
        x = sx + i * 22
        cv.rect(x, dy + 126, x + 19, dy + 149, P['ink']); cv.rect(x + 1, dy + 127, x + 18, dy + 148, P['k1'])
        cv.rect(x + 1, dy + 148, x + 18, dy + 148, P['g1'])
        if i < len(name): text(cv, x + 3, dy + 129, name[i], P['w4'], shadow=P['ink'], scale=2)
        elif i == len(name): cv.rect(x + 3, dy + 144, x + 16, dy + 145, P['g4'])
    text_c(cv, dx + dw // 2, dy + dh - 30, 'ENTER SAVES   ESC SKIPS', P['g3'], shadow=P['ink'])
    return cv

# ---------------------------------------------------------------- high scores
FAKE = [('AAA', 12345, 87), ('BBB', 11200, 80), ('CCC', 9870, 71), ('DDD', 8650, 66), ('EEE', 7410, 58),
        ('FFF', 6020, 49), ('GGG', 4880, 41), ('---', 0, 0), ('---', 0, 0), ('---', 0, 0)]
def scores_screen():
    cv = Canvas(W, H)
    night(cv, horizon=300)
    pylon(cv, 28, 340, 20, 14, 9, 40, 'vio'); pylon(cv, 620, 344, 24, 30, 9, 120, 'mag')
    dim_all(cv)
    text_c(cv, W // 2, 14, 'HIGH SCORES', P['g4'], shadow=P['c1'], scale=2)
    for sx in (-1, 1):
        for k in range(4):
            xa = W // 2 + sx * (106 + k * 8)
            ball(cv, xa, 21 + (k % 2) * 2 - k, ghost=(k == 3))
    pw, gap = 204, 6
    x0 = (W - (3 * pw + 2 * gap)) // 2
    py, ph = 40, 278
    for c, d in enumerate(['EASY', 'MEDIUM', 'HARD']):
        x = x0 + c * (pw + gap)
        panel(cv, x, py, pw, ph)
        col = {'EASY': 'e3', 'MEDIUM': 'g4', 'HARD': 'r5'}[d]
        rw = 110
        ribbon(cv, x + (pw - rw) // 2, py + 10, rw, d, tcol=col)
        rows = FAKE if c == 1 else FAKE[:4] + [('---', 0, 0)] * 6
        for i, (nm, scv, lv) in enumerate(rows):
            yy = py + 34 + i * 23
            colr = [P['g4'], P['w2'], P['c3']][i] if i < 3 else P['w3']
            if nm == '---': colr = P['w0']
            if c == 1 and i == 0:
                cv.rect(x + 9, yy - 4, x + pw - 10, yy + 11, P['v0']); cv.frame(x + 9, yy - 4, x + pw - 10, yy + 11, P['g1'])
            text(cv, x + 12 + (8 if i < 9 else 0), yy, str(i + 1), colr, shadow=P['ink'])
            text(cv, x + 40, yy, nm, colr, shadow=P['ink'])
            if nm != '---':
                s = str(scv)
                text(cv, x + 88 + (5 - len(s)) * 8, yy, s, colr, shadow=P['ink'])
                lv_s = 'L' + str(lv)
                text(cv, x + pw - 12 - len(lv_s) * 8, yy, lv_s, P['w1'], shadow=P['ink'])
    plaque(cv, W // 2 - 90, py + ph + 8, 180, 20)
    text_c(cv, W // 2, py + ph + 14, 'ESC - BACK TO MENU', P['g4'], shadow=P['ink'])
    return cv

# ---------------------------------------------------------------- sprite sheet
def sprites_sheet():
    S = 4
    cv = Canvas(320, 180, (*P['k0'], 255))
    text(cv, 6, 5, 'RICOCHET TILES - CELL 20', P['g4'], shadow=P['ink'])
    # tier ramp
    text(cv, 6, 20, 'HP TIERS (HP / BALLS), 38 BALLS', P['w1'])
    hps = [4, 9, 14, 19, 24, 28, 33, 38, 48, 57, 71, 128]
    for i, hp in enumerate(hps):
        cv.rect(6 + i * 21, 31, 6 + i * 21 + 19, 50, P['k1'])
        block(cv, 6 + i * 21, 31, hp, BALLS)
    labs = ['1/4', '1/2', '3/4', '1', '1.5', 'MAX']
    for i, lb in enumerate(labs):
        text_c(cv, 6 + i * 42 + 20, 53, lb, P['w0'])
    # specials
    y = 66
    text(cv, 6, y, 'WEDGES', P['w1']); text(cv, 110, y, 'PRISM', P['w1']); text(cv, 160, y, 'EXTRA', P['w1'])
    text(cv, 214, y, 'BALL', P['w1']); text(cv, 258, y, 'LAUNCH', P['w1'])
    for i, o in enumerate(['TL', 'TR', 'BL', 'BR']):
        cv.rect(6 + i * 24, y + 12, 6 + i * 24 + 19, y + 31, P['k1']); wedge(cv, 6 + i * 24, y + 12, o)
    cv.rect(112, y + 12, 131, y + 31, P['k1']); prism(cv, 112, y + 12)
    cv.rect(166, y + 12, 185, y + 31, P['k1']); pickup(cv, 166, y + 12)
    cv.rect(216, y + 12, 235, y + 31, P['k1']); ball(cv, 225, y + 21)
    cv.rect(262, y + 12, 300, y + 31, P['k1']); launcher(cv, 274, y + 30); digits(cv, 284, y + 21, 'x38', P['g4'], P['ink'])
    # aim line + spark + rare flip
    y = 110
    text(cv, 6, y, 'AIM', P['w1']); text(cv, 110, y, 'HIT SPARK', P['w1']); text(cv, 214, y, 'GHOST', P['w1'])
    for k in range(12):
        cv.px(8 + k * 5, y + 34 - k * 2, P['g4']); cv.px(9 + k * 5, y + 34 - k * 2, P['g2'])
    for k in range(6):
        cv.px(70 + k * 5, y + 12 + k * 2, P['t2'])
    spark(cv, 66, y + 11, col='t3')
    cv.rect(112, y + 12, 170, y + 31, P['k1']); spark(cv, 122, y + 21); spark(cv, 138, y + 21, big=True); spark(cv, 156, y + 21, col='t3')
    text(cv, 150, y + 34, 'FLIP', P['w0'])
    cv.rect(216, y + 12, 235, y + 31, P['k1']); ball(cv, 225, y + 21, ghost=True)
    text(cv, 6, 156, 'DIGITS 4X7, 3 FIT A CELL', P['w0'])
    digits(cv, 210, 156, '0123456789', P['w4'], P['ink'])
    return cv

# ---------------------------------------------------------------- output
def save(cv, name, also3=True):
    cv.save(ART + name.replace('.png', '_640x360.png'), rgb=True)
    cv.save(OUT + name, scale=2, rgb=True)
    if also3: cv.save(OUT + name.replace('.png', '_1920x1080.png'), scale=3, rgb=True)

if __name__ == '__main__':
    only = sys.argv[1:] or None
    jobs = {
        'title_menu.png': lambda: title_menu(),
        'title_menu_empty.png': lambda: title_scene(),
        'play.png': lambda: play_scene('flight'),
        'play_aim.png': lambda: play_scene('aim'),
        'pause.png': pause_screen,
        'name_entry.png': name_entry,
        'scores.png': scores_screen,
    }
    for n, f in jobs.items():
        if only and n.split('.')[0] not in only: continue
        save(f(), n)
        print('wrote', n)
    if not only or 'sprites' in only:
        sp = sprites_sheet()
        sp.save(OUT + 'sprites.png', scale=4, rgb=True)
        sp.save(ART + 'sprites_1x.png', rgb=True)
        sp.save(OUT + 'sprites_x2_playsize.png', scale=2, rgb=True)
        print('wrote sprites.png')
