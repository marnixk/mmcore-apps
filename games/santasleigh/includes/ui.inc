' ui.inc - sprite blits (with edge clipping), bars, and dialog frames.

dim integer uis_s, uis_sx, uis_sy, uis_dx, uis_dy, uis_w, uis_h

sub af(x, y, w, h, c)
  local s = scr.sc
  if w > 0 and h > 0 then box x * s, y * s, w * s, h * s, 1, c, c
end sub

' Clipped transparent sprite blit from PG_SHEET in art units
sub ui.spr(sx, sy, w, h, x, y)
  uis_sx = sx : uis_sy = sy
  uis_dx = x  : uis_dy = y
  uis_w  = w  : uis_h  = h
  if uis_dx < 0 then
    uis_sx = uis_sx - uis_dx
    uis_w  = uis_w + uis_dx
    uis_dx = 0
  end if
  if uis_dy < 0 then
    uis_sy = uis_sy - uis_dy
    uis_h  = uis_h + uis_dy
    uis_dy = 0
  end if
  if uis_dx + uis_w > lay.aw then uis_w = lay.aw - uis_dx
  if uis_dy + uis_h > lay.ah then uis_h = lay.ah - uis_dy
  if uis_w <= 0 or uis_h <= 0 then exit sub
  uis_s = scr.sc
  blit uis_sx * uis_s, uis_sy * uis_s, uis_dx * uis_s, uis_dy * uis_s, uis_w * uis_s, uis_h * uis_s, PG_SHEET, 4
end sub

sub ui.bar(x, y, w)
  af x, y, w, 15, C_ICE2
  af x, y, w, 1, C_ICE4
  af x, y, 3, 15, C_GLD4
end sub

dim ui.py
function ui.dialog(n$, w, h)
  local x
  x = (lay.aw - w) \ 2
  ui.py = (lay.ah - h) \ 2
  page write PG_BACK
  load png "gfx/" + n$ + "_" + lay.res$ + ".png", (x - 2) * scr.sc, (ui.py - 2) * scr.sc
  ui.dialog = x
end function
