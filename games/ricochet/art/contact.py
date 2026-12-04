"""contact sheet of the RICOCHET mockups (1x art, labelled)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ric_gfx import *
from PIL import Image
A = '/workspace/ricochet/mockups/art640/'
items = [('TITLE + MENU', 'title_menu_640x360.png'), ('TITLE (EMPTY PANELS)', 'title_menu_empty_640x360.png'),
         ('PLAY - SWARM IN FLIGHT', 'play_640x360.png'), ('PLAY - AIMING', 'play_aim_640x360.png'),
         ('PAUSE', 'pause_640x360.png'), ('GAME OVER - NAME ENTRY', 'name_entry_640x360.png'),
         ('HIGH SCORES (PLACEHOLDER ROWS)', 'scores_640x360.png'), ('TILES', 'sprites_1x.png')]
pad, lab = 12, 16
cw, ch = 2 * 640 + 3 * pad, 4 * (360 + lab) + 5 * pad + 20
cv = Canvas(cw, ch, (*P['k0'], 255))
text(cv, pad, 8, 'RICOCHET - MOCKUPS FOR REVIEW (ART 640X360, SHOWN AT 1X)', P['g4'], shadow=P['ink'])
for i, (name, f) in enumerate(items):
    c, r = i % 2, i // 2
    x = pad + c * (640 + pad); y = 20 + pad + r * (360 + lab + pad)
    text(cv, x, y, name, P['w2'])
    im = Image.open(A + f).convert('RGBA')
    if im.size != (640, 360): im = im.resize((640, 360), Image.NEAREST)
    cv.paste_im(im, x, y + lab)
cv.save('/workspace/ricochet/mockups/contact_sheet.png', rgb=True)
print('ok', cw, ch)
