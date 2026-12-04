# RICOCHET art (mockups, no game code)

Generator: `python3 art/ric_mockups.py [title_menu play ...]` then `python3 art/contact.py`.
- `art/pix.py`      Canvas + Press Start 2P 8px font helpers (copied from Tetris src/pix.py)
- `art/ric_gfx.py`  palette, block tiers, 4x7 block digits, wedge/prism/pickup/ball/launcher, crystals, pylons,
                    beam, floor grid, panels/ribbons/keycaps, ornate well frame, RICOCHET logo
- `art/ric_mockups.py` screen composition + a tiny ricochet sim that places the swarm along a real bounce path
Outputs: `mockups/*.png` (1280x720, x2), `mockups/*_1920x1080.png` (x3), `mockups/art640/*_640x360.png` (1x art).

Layout (art units, 640x360): well 7 cols x 15 rows of 20 (row 14 = launch row; a block entering it = game over),
frame 158x318 at (241,21), thickness 9, well interior 140x300 at (250,30). Title menu panel 236x146 at (372,104),
prompt panel 236x40 at (372,258).
