#!/usr/bin/env python3
"""Generate games/ricochet/gfx/*.png and includes/layouts.inc from art/."""
import os, sys, math

ART = os.path.dirname(os.path.abspath(__file__))
GAME = os.path.dirname(ART)
GFX = os.path.join(GAME, 'gfx')
INC = os.path.join(GAME, 'includes')
sys.path.insert(0, ART)

import ric_gfx as rg
from ric_gfx import (
    Canvas, P, PAL, CELL, block, wedge, prism, pickup, ball, spark,
    launcher, panel, ribbon, divider, keycap, text, text_c, digits, tier_of, TIERS, DIG, plaque,
    well_frame, well_interior, logo, CLEAR, pylon, beam, moon,
)
import ric_mockups as rm

LAYOUTS = [
    dict(mode=19, sw=1366, sh=768, sc=2, res='1366x768', aw=683, ah=384),
    dict(mode=20, sw=683, sh=384, sc=1, res='683x384', aw=683, ah=384),
    dict(mode=16, sw=1920, sh=1080, sc=3, res='1920x1080', aw=640, ah=360),
    dict(mode=11, sw=1280, sh=720, sc=2, res='1280x720', aw=640, ah=360),
    dict(mode=1, sw=800, sh=600, sc=1, res='800x600', aw=800, ah=600),
]

COLS, ROWS, TH = 7, 15, 9
SH_BLK_X, SH_BLK_Y = 0, 0
SH_WEDGE_X, SH_WEDGE_Y = 140, 0
SH_PRISM_X, SH_PRISM_Y = 200, 0
SH_PLUS_X, SH_PLUS_Y = 220, 0
SH_BALL_X, SH_BALL_Y = 240, 0
SH_SPARK_X, SH_SPARK_Y = 264, 0
SH_DIG_X, SH_DIG_Y = 288, 0
SH_DITHER_X, SH_DITHER_Y = 152, 16
SH_PILL_X, SH_PILL_Y = 272, 24
SH_NB_X, SH_NB_Y = 272, 72
FS_Y = 96
NB_W, NB_H = 112, 22
BALL_SZ = 8
DIG_W, DIG_H = 4, 7


def layout_geom(aw, ah):
    fw = COLS * CELL + 2 * TH
    fh = ROWS * CELL + 2 * TH
    fx = (aw - fw) // 2
    fy = max(6, (ah - fh) // 2)
    wx, wy = fx + TH, fy + TH
    floor_y = wy + ROWS * CELL
    lx = wx + (COLS * CELL) // 2
    ly = floor_y + 14
    mw, mh = 236, 146
    if aw >= 620 and aw / max(1, ah) >= 1.5:
        mx = aw - mw - 24
        my = max(48, fy + 8)
    else:
        mx = (aw - mw) // 2
        my = min(ah - mh - 56, fy + fh + 8)
    px, py = mx, my + mh + 10
    pw, ph = mw, 40
    sx = (aw - 380) // 2 if aw >= 400 else 14
    sy = 80 if ah >= 300 else 60
    sstep = 20 if ah >= 360 else 17
    return dict(
        fx=fx, fy=fy, wx=wx, wy=wy, floor_y=floor_y, lx=lx, ly=ly,
        mx=mx, my=my, mw=mw, mh=mh, px=px, py=py, pw=pw, ph=ph,
        sx=sx, sy=sy, sw=380, sh=ah - sy - 28, sstep=sstep,
    )


def apply_mockup_layout(aw, ah, geom):
    rg.W, rg.H = aw, ah
    rm.W, rm.H = aw, ah
    _night = rm.night
    def night(cv, horizon=300):
        return _night(cv, horizon=min(horizon, ah - 1))
    rm.night = night
    rm.COLS, rm.ROWS, rm.TH, rm.CELL = COLS, ROWS, TH, CELL
    rm.FX, rm.FY = geom['fx'], geom['fy']
    rm.WX, rm.WY = geom['wx'], geom['wy']
    rm.FW = COLS * CELL + 2 * TH
    rm.FH = ROWS * CELL + 2 * TH
    rm.FLOOR = geom['floor_y']
    rm.DANGER_ROW = ROWS - 1
    rm.MX, rm.MY, rm.MW, rm.MH = geom['mx'], geom['my'], geom['mw'], geom['mh']
    rm.PX, rm.PY, rm.PW_, rm.PH_ = geom['px'], geom['py'], geom['pw'], geom['ph']
    rm.LAUNCH_X = geom['wx'] + 47


def build_sheet():
    cv = Canvas(384, 128, (*P['k0'], 255))
    balls = 38
    hps = [4, 14, 24, 33, 48, 71, 128]
    for ti, hp in enumerate(hps):
        block(cv, SH_BLK_X + ti * CELL, SH_BLK_Y, hp, balls)
    for i, o in enumerate(['TL', 'TR', 'BL', 'BR']):
        wedge(cv, SH_WEDGE_X + i * CELL, SH_WEDGE_Y, o)
    prism(cv, SH_PRISM_X, SH_PRISM_Y)
    pickup(cv, SH_PLUS_X, SH_PLUS_Y)
    for f in range(3):
        ball(cv, SH_BALL_X + f * BALL_SZ + 4, SH_BALL_Y + 4)
    spark(cv, SH_SPARK_X + 4, SH_SPARK_Y + 4)
    spark(cv, SH_SPARK_X + 20, SH_SPARK_Y + 4, big=True)
    for d in range(10):
        rows = DIG[str(d)]
        for pass_ in (0, 1):
            for rowi, row in enumerate(rows):
                for coli, ch in enumerate(row):
                    if ch == '.':
                        continue
                    xx = SH_DIG_X + d * DIG_W + coli
                    yy = SH_DIG_Y + rowi + (1 if pass_ == 0 else 0)
                    col = P['ink'] if pass_ == 0 else P['w4']
                    if pass_ == 0 and coli == len(row) - 1:
                        continue
                    if pass_ == 1 or coli < len(row) - 1:
                        cv.px(xx + (1 if pass_ == 0 else 0), yy + (1 if pass_ == 0 else 0), col)
    for yy in range(8):
        for xx in range(8):
            if (xx + yy) % 2 == 0:
                cv.px(SH_DITHER_X + xx, SH_DITHER_Y + yy, P['n1'])
            else:
                cv.px(SH_DITHER_X + xx, SH_DITHER_Y + yy, P['n2'])
    for pi, (nm, sel) in enumerate([('E', 0), ('M', 1), ('H', 2), ('E', 1), ('M', 0), ('H', 1)]):
        x = SH_PILL_X + (pi % 2) * 62
        y = SH_PILL_Y + (pi // 2) * 16
        cv.rect(x, y, x + 59, y + 14, P['ink'])
        cv.rect(x + 1, y + 1, x + 58, y + 13, P['v2'] if sel else P['k0'])
        text(cv, x + 22, y + 4, nm, P['g4'] if sel else P['w0'])
    cv.rect(SH_NB_X, SH_NB_Y, SH_NB_X + NB_W - 1, SH_NB_Y + NB_H - 1, P['ink'])
    cv.rect(SH_NB_X + 1, SH_NB_Y + 1, SH_NB_X + NB_W - 2, SH_NB_Y + NB_H - 2, P['k1'])
    small = " !#%'()*+,-./0123456789:<>?ABCDEFGHIJKLMNOPQRSTUVWXYZ_[]{}"
    for i, ch in enumerate(small):
        if ch == ' ':
            continue
        text(cv, (i % 30) * 9, FS_Y + (i // 30) * 18, ch, P['w3'], shadow=P['ink'])
    return cv


def scores_backdrop(aw, ah, geom):
    cv = Canvas(aw, ah)
    rm.night(cv, horizon=min(300, ah - 60))
    pylon(cv, max(20, geom['fx'] - 80), ah - 20, 20, 14, 9, 40, 'vio')
    pylon(cv, min(aw - 44, geom['fx'] + geom['mw'] + 40), ah - 16, 24, 30, 9, 120, 'mag')
    rm.dim_all(cv)
    text_c(cv, aw // 2, 14, 'HIGH SCORES', P['g4'], shadow=P['c1'], scale=2 if aw >= 640 else 1)
    pw, gap = 204 if aw >= 640 else (aw - 24) // 3, 6
    x0 = (aw - (3 * pw + 2 * gap)) // 2
    py, ph = geom['sy'] - 40, geom['sh'] + 20
    for c, d in enumerate(['EASY', 'MEDIUM', 'HARD']):
        x = x0 + c * (pw + gap)
        panel(cv, x, py, pw, ph)
        col = {'EASY': 'e3', 'MEDIUM': 'g4', 'HARD': 'r5'}[d]
        ribbon(cv, x + (pw - 110) // 2, py + 10, 110, d, tcol=col)
    plaque_y = py + ph + 8
    if plaque_y + 20 < ah:
        plaque(cv, aw // 2 - 90, plaque_y, 180, 20)
        text_c(cv, aw // 2, plaque_y + 6, 'ESC - BACK TO MENU', P['g4'], shadow=P['ink'])
    return cv


def clear_panel(aw, ah):
    cv = Canvas(aw, ah, (*P['k0'], 0))
    dw, dh = 280, 168
    dx, dy = (aw - dw) // 2, (ah - dh) // 2
    panel(cv, dx, dy, dw, dh)
    ribbon(cv, dx + 70, dy + 12, 140, 'LEVEL CLEAR')
    text(cv, dx + 36, dy + 52, 'HITS', P['g3'], shadow=P['ink'])
    text(cv, dx + 36, dy + 68, 'SCORE', P['g3'], shadow=P['ink'])
    divider(cv, dx + 24, dx + dw - 25, dy + dh - 44)
    text_c(cv, dx + dw // 2, dy + dh - 28, 'ENTER TO CONTINUE', P['t3'], shadow=P['ink'])
    return cv


def over_panel(aw, ah):
    cv = Canvas(aw, ah, (*P['k0'], 0))
    dw, dh = 300, 196
    dx, dy = (aw - dw) // 2, (ah - dh) // 2
    panel(cv, dx, dy, dw, dh)
    ribbon(cv, dx + 70, dy + 12, 160, 'GAME OVER')
    for i, lb in enumerate(['SCORE', 'LEVEL', 'BALLS']):
        text(cv, dx + 36, dy + 42 + i * 16, lb, P['g3'], shadow=P['ink'])
    divider(cv, dx + 24, dx + dw - 25, dy + 118)
    text_c(cv, dx + dw // 2, dy + 128, 'ENTER YOUR NAME', P['w1'])
    return cv


def save_layouts():
    lines = [
        "' layouts.inc - GENERATED by art/gen_game_assets.py, do not edit by hand.",
        "' Art coordinates are in ART units (multiply by lay.sc for screen pixels).",
        "const LAY_N = 5",
        "dim lay.modes(LAY_N - 1) = (19, 20, 16, 11, 1)",
        "dim lay.ws(LAY_N - 1) = (1366, 683, 1920, 1280, 800)",
        "dim lay.hs(LAY_N - 1) = (768, 384, 1080, 720, 600)",
        "",
        "sub lay.set(i)",
        "  lay.cols = 7",
        "  lay.rows = 15",
        "  lay.cell = 20",
        "  lay.th = 9",
        "  lay.kill_row = 14",
        "  select case i",
    ]
    for i, L in enumerate(LAYOUTS):
        g = layout_geom(L['aw'], L['ah'])
        lines.append(f"    case {i}")
        lines.append(f"      lay.mode = {L['mode']} : lay.W = {L['sw']} : lay.H = {L['sh']} : lay.sc = {L['sc']} : lay.res$ = \"{L['res']}\"")
        lines.append(f"      lay.aw = {L['aw']} : lay.ah = {L['ah']}")
        lines.append(f"      lay.fx = {g['fx']} : lay.fy = {g['fy']} : lay.wx = {g['wx']} : lay.wy = {g['wy']}")
        lines.append(f"      lay.floor_y = {g['floor_y']}")
        lines.append(f"      lay.lx = {g['lx']} : lay.ly = {g['ly']}")
        lines.append(f"      lay.mx = {g['mx']} : lay.my = {g['my']} : lay.mw = {g['mw']} : lay.mh = {g['mh']}")
        lines.append(f"      lay.px = {g['px']} : lay.py = {g['py']} : lay.pw = {g['pw']} : lay.ph = {g['ph']}")
        lines.append(f"      lay.sx = {g['sx']} : lay.sy = {g['sy']} : lay.sw = {g['sw']} : lay.sh = {g['sh']} : lay.sstep = {g['sstep']}")
    lines += [
        "  end select",
        "end sub",
        "",
        "const T_EMPTY = 0, T_BLOCK = 1, T_WEDGE = 2, T_PRISM = 3, T_PLUS = 4",
        "const W_NE = 0, W_NW = 1, W_SE = 2, W_SW = 3",
        f"const DIG_W = {DIG_W}, DIG_H = {DIG_H}",
        f"const BALL_SZ = {BALL_SZ}",
        f"const SH_BLK_X = {SH_BLK_X}, SH_BLK_Y = {SH_BLK_Y}",
        f"const SH_WEDGE_X = {SH_WEDGE_X}, SH_WEDGE_Y = {SH_WEDGE_Y}",
        f"const SH_PRISM_X = {SH_PRISM_X}, SH_PRISM_Y = {SH_PRISM_Y}",
        f"const SH_PLUS_X = {SH_PLUS_X}, SH_PLUS_Y = {SH_PLUS_Y}",
        f"const SH_BALL_X = {SH_BALL_X}, SH_BALL_Y = {SH_BALL_Y}",
        f"const SH_SPARK_X = {SH_SPARK_X}, SH_SPARK_Y = {SH_SPARK_Y}",
        f"const SH_DIG_X = {SH_DIG_X}, SH_DIG_Y = {SH_DIG_Y}",
        f"const SH_PILL_X = {SH_PILL_X}, SH_PILL_Y = {SH_PILL_Y}",
        f"const SH_NB_X = {SH_NB_X}, SH_NB_Y = {SH_NB_Y}",
        f"const NB_W = {NB_W}, NB_H = {NB_H}",
        f"const FS_Y = {FS_Y}, FS_N = 30",
        'const SMALL$ = " !#%\'()*+,-./0123456789:<>?ABCDEFGHIJKLMNOPQRSTUVWXYZ_[]{}"',
        "const F_WHITE = 0, F_CYAN = 1, F_BLUE = 2, F_ORANGE = 3, F_RED = 4, F_GOLD = 5",
        "const F_GREY = 6, F_DIM = 7, F_HOT = 8, F_GREEN = 9, F_CREAM = 5",
        "const PAUSE_W = 280, PAUSE_H = 168, OVER_W = 300, OVER_H = 196, LEVEL_W = 280, LEVEL_H = 168",
    ]
    palette = [
        ("C_K", "4, 6, 13"), ("C_N0", "7, 10, 22"), ("C_N1", "11, 18, 38"), ("C_N2", "19, 34, 66"),
        ("C_N3", "28, 50, 98"), ("C_N4", "42, 72, 132"), ("C_CL0", "6, 38, 60"), ("C_CL1", "10, 55, 84"),
        ("C_CL2", "16, 86, 125"), ("C_CL3", "26, 127, 171"), ("C_C1", "21, 148, 198"), ("C_C2", "42, 203, 243"),
        ("C_C3", "134, 243, 255"), ("C_W", "228, 251, 255"), ("C_WW", "255, 255, 255"),
        ("C_O1", "255, 91, 20"), ("C_O2", "255, 155, 48"), ("C_O3", "255, 217, 140"),
        ("C_S2", "59, 75, 105"), ("C_S3", "123, 144, 178"), ("C_S4", "182, 198, 222"),
        ("C_R0", "48, 10, 8"), ("C_R1", "112, 21, 9"), ("C_R2", "201, 41, 13"),
    ]
    for name, rgb in palette:
        lines.append(f"const {name} = rgb({rgb})")
    path = os.path.join(INC, 'layouts.inc')
    with open(path, 'w') as f:
        f.write('\n'.join(lines) + '\n')
    print('wrote', path)


def main():
    os.makedirs(GFX, exist_ok=True)
    sheet = build_sheet()
    for L in LAYOUTS:
        res = L['res']
        sc = L['sc']
        aw, ah = L['aw'], L['ah']
        geom = layout_geom(aw, ah)
        apply_mockup_layout(aw, ah, geom)
        sheet.save(os.path.join(GFX, f'sheet_{res}.png'), scale=sc, rgb=True)
        rm.title_scene().save(os.path.join(GFX, f'title_{res}.png'), scale=sc, rgb=True)
        rm.scene_play().save(os.path.join(GFX, f'game_{res}.png'), scale=sc, rgb=True)
        scores_backdrop(aw, ah, geom).save(os.path.join(GFX, f'scores_{res}.png'), scale=sc, rgb=True)
        rm.pause_screen().save(os.path.join(GFX, f'pause_{res}.png'), scale=sc, rgb=True)
        clear_panel(aw, ah).save(os.path.join(GFX, f'clear_{res}.png'), scale=sc, rgb=True)
        over_panel(aw, ah).save(os.path.join(GFX, f'over_{res}.png'), scale=sc, rgb=True)
        print('gfx', res)
    save_layouts()
    make_hub_assets()


def make_hub_assets():
    info = os.path.join(GAME, 'INFO')
    os.makedirs(info, exist_ok=True)
    apply_mockup_layout(640, 360, layout_geom(640, 360))
    hero = rm.title_scene()
    from PIL import Image
    im = Image.open(os.path.join(GFX, 'game_1280x720.png')).convert('RGBA')
    im = im.resize((640, 360), Image.NEAREST)
    im.save(os.path.join(info, 'HERO.PNG'))
    icon = Image.open(os.path.join(GFX, 'sheet_1280x720.png')).crop((0, 0, 32, 32))
    icon.save(os.path.join(info, 'ICON.PNG'))
    thumb = im.resize((160, 90), Image.NEAREST)
    thumb.save(os.path.join(info, 'THUMB.PNG'))
    for i, name in enumerate(['title_1280x720', 'game_1280x720', 'pause_1280x720', 'scores_1280x720'], 1):
        src = os.path.join(GFX, name + '.png')
        if os.path.isfile(src):
            Image.open(src).convert('RGBA').resize((640, 360), Image.NEAREST).save(
                os.path.join(info, f'SHOT{i}.PNG'))


if __name__ == '__main__':
    main()