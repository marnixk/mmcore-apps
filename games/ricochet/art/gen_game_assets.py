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

COLS, ROWS, TH = 9, 15, 9
SH_BLK_X, SH_BLK_Y = 0, 0
SH_WEDGE_X, SH_WEDGE_Y = 140, 0
SH_PRISM_X, SH_PRISM_Y = 220, 0
SH_PLUS_X, SH_PLUS_Y = 240, 0
SH_BALL_X, SH_BALL_Y = 260, 0
SH_LAUNCH_X, SH_LAUNCH_Y = 300, 0
SH_SPARK_X, SH_SPARK_Y = 340, 0
SH_DIG_X, SH_DIG_Y = 0, 24
SH_DITHER_X, SH_DITHER_Y = 80, 24
SH_PILL_X, SH_PILL_Y = 0, 40
SH_NB_X, SH_NB_Y = 160, 40
FS_Y = 110
NB_W, NB_H = 112, 22
BALL_SZ = 8
DIG_W, DIG_H = 5, 8
PILL_W, PILL_H = 66, 16


def layout_geom(aw, ah):
    fw = COLS * CELL + 2 * TH
    fh = ROWS * CELL + 2 * TH
    if aw == 640 and ah == 360:
        fx, fy = (aw - fw) // 2, 21
        mx, my, mw, mh = 372, 104, 236, 146
        px, py, pw, ph = 372, 258, 236, 40
    else:
        fx = (aw - fw) // 2
        fy = max(8, (ah - fh) // 2)
        mw, mh, pw, ph = 236, 146, 236, 40
        mx = min(aw - mw - 12, fx + fw + 12)
        if mx < 8:
            mx = (aw - mw) // 2
        my = 104 if ah >= 340 else 80
        px, py = mx, my + mh + 8
        if py + ph > ah - 4:
            py = ah - ph - 8
    wx, wy = fx + TH, fy + TH
    floor_y = wy + ROWS * CELL - 1
    lx = wx + (COLS * CELL) // 2
    ly = floor_y
    sx = max(8, (aw - 620) // 2)
    sh = 248
    sstep = 19 if ah >= 340 else 16
    # Center the full high-score block: title (16) + gap (12) + panel (sh) + gap (12) + plaque (20)
    block_h = 16 + 12 + sh + 12 + 20
    top_y = max(8, (ah - block_h) // 2)
    sy = top_y + 28
    return dict(
        fx=fx, fy=fy, wx=wx, wy=wy, floor_y=floor_y, lx=lx, ly=ly,
        mx=mx, my=my, mw=mw, mh=mh, px=px, py=py, pw=pw, ph=ph,
        sx=sx, sy=sy, sw=min(620, aw - 16), sh=sh, sstep=sstep,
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


FONT_COLS = {
    0: (P['w3'], P['ink']),
    1: (P['t3'], P['ink']),
    2: (P['t2'], P['ink']),
    3: (P['c3'], P['ink']),
    4: (P['r5'], P['ink']),
    5: (P['g4'], P['ink']),
    6: (P['w1'], P['ink']),
    7: (P['w0'], P['ink']),
    8: (P['c4'], P['ink']),
    9: (P['e3'], P['ink']),
}


def build_sheet():
    cv = Canvas(420, 320, (0, 0, 0, 255))
    balls = 38
    hps = [4, 14, 24, 33, 48, 71, 128]
    for ti, hp in enumerate(hps[:6]):
        block(cv, SH_BLK_X + ti * CELL, SH_BLK_Y, hp, balls, label=False)
    for i, o in enumerate(['TL', 'TR', 'BL', 'BR']):
        wedge(cv, SH_WEDGE_X + i * CELL, SH_WEDGE_Y, o)
    prism(cv, SH_PRISM_X, SH_PRISM_Y)
    pickup(cv, SH_PLUS_X, SH_PLUS_Y)
    for f in range(3):
        ball(cv, SH_BALL_X + f * BALL_SZ + 4, SH_BALL_Y + 4)
    launcher(cv, SH_LAUNCH_X + 16, SH_LAUNCH_Y + 18)
    spark(cv, SH_SPARK_X + 6, SH_SPARK_Y + 8)
    spark(cv, SH_SPARK_X + 18, SH_SPARK_Y + 8, big=True, col='t3')
    for d in range(10):
        digits(cv, SH_DIG_X + d * DIG_W, SH_DIG_Y, str(d), P['w4'], P['ink'])
    for yy in range(8):
        for xx in range(8):
            cv.px(SH_DITHER_X + xx, SH_DITHER_Y + yy, (0, 0, 0, 255) if (xx + yy) % 2 == 0 else (*P['n0'], 255))
    names = [('EASY', 'e3'), ('MEDIUM', 'g4'), ('HARD', 'r5')]
    for i, (nm, col) in enumerate(names):
        rm.pill(cv, SH_PILL_X + 70, SH_PILL_Y + i * 18, PILL_W, PILL_H, nm, False, col)
        rm.pill(cv, SH_PILL_X, SH_PILL_Y + i * 18, PILL_W, PILL_H, nm, True, col)
    cv.rect(SH_NB_X, SH_NB_Y, SH_NB_X + NB_W - 1, SH_NB_Y + NB_H - 1, P['ink'])
    cv.rect(SH_NB_X + 1, SH_NB_Y + 1, SH_NB_X + NB_W - 2, SH_NB_Y + NB_H - 2, P['k1'])
    small = " !#%'()*+,-./0123456789:<>?ABCDEFGHIJKLMNOPQRSTUVWXYZ_[]{}"
    for st, (fg, sh) in FONT_COLS.items():
        y0 = FS_Y + 18 * st
        for i, ch in enumerate(small):
            if ch == ' ':
                continue
            col = i % 30
            row = i // 30
            text(cv, col * 9, y0 + row * 9, ch, fg, shadow=sh)
    return cv


def scores_backdrop(aw, ah, geom):
    cv = Canvas(aw, ah)
    rm.night(cv, horizon=min(300, ah - 60))
    pylon(cv, max(20, geom['fx'] - 80), ah - 20, 20, 14, 9, 40, 'vio')
    pylon(cv, min(aw - 44, geom['fx'] + geom['mw'] + 40), ah - 16, 24, 30, 9, 120, 'mag')
    rm.dim_all(cv, 0, 0, aw - 1, ah - 1)
    py, ph = geom['sy'], geom['sh']
    title_y = max(6, py - 28)
    text_c(cv, aw // 2, title_y, 'HIGH SCORES', P['g4'], shadow=P['c1'], scale=2 if aw >= 640 else 1)
    pw, gap = 204 if aw >= 640 else (aw - 24) // 3, 6
    x0 = (aw - (3 * pw + 2 * gap)) // 2
    for c, d in enumerate(['EASY', 'MEDIUM', 'HARD']):
        x = x0 + c * (pw + gap)
        panel(cv, x, py, pw, ph)
        col = {'EASY': 'e3', 'MEDIUM': 'g4', 'HARD': 'r5'}[d]
        ribbon(cv, x + (pw - 110) // 2, py + 10, 110, d, tcol=col)
        divider(cv, x + 10, x + pw - 11, py + 41)
    plaque_y = py + ph + 12
    if plaque_y + 20 <= ah - 4:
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
    dw, dh = 290, 200
    dx, dy = (aw - dw) // 2, (ah - dh) // 2
    panel(cv, dx, dy, dw, dh)
    ribbon(cv, dx + (dw - 170) // 2, dy + 12, 170, 'GAME OVER')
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
        f"const LAY_COLS = {COLS}",
        "dim lay.modes(LAY_N - 1) = (19, 20, 16, 11, 1)",
        "dim lay.ws(LAY_N - 1) = (1366, 683, 1920, 1280, 800)",
        "dim lay.hs(LAY_N - 1) = (768, 384, 1080, 720, 600)",
        "",
        "sub lay.set(i)",
        f"  lay.cols = {COLS}",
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
        f"const SH_LAUNCH_X = {SH_LAUNCH_X}, SH_LAUNCH_Y = {SH_LAUNCH_Y}",
        "const PILL_W = 66, PILL_H = 16",
        f"const BALL_SZ = {BALL_SZ}",
        f"const SH_BLK_X = {SH_BLK_X}, SH_BLK_Y = {SH_BLK_Y}",
        f"const SH_WEDGE_X = {SH_WEDGE_X}, SH_WEDGE_Y = {SH_WEDGE_Y}",
        f"const SH_PRISM_X = {SH_PRISM_X}, SH_PRISM_Y = {SH_PRISM_Y}",
        f"const SH_PLUS_X = {SH_PLUS_X}, SH_PLUS_Y = {SH_PLUS_Y}",
        f"const SH_BALL_X = {SH_BALL_X}, SH_BALL_Y = {SH_BALL_Y}",
        f"const SH_SPARK_X = {SH_SPARK_X}, SH_SPARK_Y = {SH_SPARK_Y}",
        f"const SH_DIG_X = {SH_DIG_X}, SH_DIG_Y = {SH_DIG_Y}",
        f"const SH_DITHER_X = {SH_DITHER_X}, SH_DITHER_Y = {SH_DITHER_Y}",
        f"const SH_PILL_X = {SH_PILL_X}, SH_PILL_Y = {SH_PILL_Y}",
        f"const SH_NB_X = {SH_NB_X}, SH_NB_Y = {SH_NB_Y}",
        f"const NB_W = {NB_W}, NB_H = {NB_H}",
        f"const FS_Y = {FS_Y}, FS_N = 30",
        'const SMALL$ = " !#%\'()*+,-./0123456789:<>?ABCDEFGHIJKLMNOPQRSTUVWXYZ_[]{}"',
        "const F_WHITE = 0, F_CYAN = 1, F_BLUE = 2, F_ORANGE = 3, F_RED = 4, F_GOLD = 5",
        "const F_GREY = 6, F_DIM = 7, F_HOT = 8, F_GREEN = 9, F_CREAM = 5",
        "const PAUSE_W = 300, PAUSE_H = 196, OVER_W = 290, OVER_H = 200, LEVEL_W = 280, LEVEL_H = 168",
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
        save_dialog(rm.pause_screen(), os.path.join(GFX, f'pause_{res}.png'), 300, 196, sc)
        save_dialog(clear_panel(aw, ah), os.path.join(GFX, f'clear_{res}.png'), 280, 168, sc)
        save_dialog(over_panel(aw, ah), os.path.join(GFX, f'over_{res}.png'), 290, 200, sc)
        print('gfx', res)
    save_layouts()
    make_hub_assets()


def save_dialog(cv, path, dw, dh, sc):
    m = 2
    dx = (cv.w - dw) // 2
    dy = (cv.h - dh) // 2
    cv.crop(dx - m, dy - m, dw + 2 * m, dh + 2 * m).save(path, scale=sc, rgb=False)


def make_hub_assets():
    info = os.path.join(GAME, 'INFO')
    os.makedirs(info, exist_ok=True)
    apply_mockup_layout(640, 360, layout_geom(640, 360))
    hero = rm.title_scene(hero=True)
    hero.save(os.path.join(info, 'HERO.PNG'), rgb=True)
    from PIL import Image
    icon = Image.open(os.path.join(GFX, 'sheet_1280x720.png')).crop((0, 0, 32, 32))
    icon.save(os.path.join(info, 'ICON.PNG'))
    thumb = hero.img().resize((160, 90), Image.NEAREST)
    thumb.save(os.path.join(info, 'THUMB.PNG'))
    for i, name in enumerate(['title_1280x720', 'game_1280x720', 'pause_1280x720', 'scores_1280x720'], 1):
        src = os.path.join(GFX, name + '.png')
        if os.path.isfile(src):
            Image.open(src).convert('RGBA').resize((640, 360), Image.NEAREST).save(
                os.path.join(info, f'SHOT{i}.PNG'))


if __name__ == '__main__':
    main()