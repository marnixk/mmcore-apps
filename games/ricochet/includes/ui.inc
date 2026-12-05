' ui.inc - drawing helpers (art units unless noted).

sub af(x, y, w, h, c)
  local s = scr.sc
  if w > 0 and h > 0 then box x * s, y * s, w * s, h * s, 1, c, c
end sub

sub ui.spr(sx, sy, w, h, x, y)
  local s = scr.sc
  blit sx * s, sy * s, x * s, y * s, w * s, h * s, PG_SHEET, 4
end sub

sub ui.bar(x, y, w)
  af x, y, w, 17, C_N3
  af x, y, w, 1, C_N4
  af x, y, 2, 17, C_C2
end sub

sub ui.pill(x, y, i, sel)
  local sx
  sx = SH_PILL_X
  if sel = 0 then sx = SH_PILL_X + 70
  ui.spr(sx, SH_PILL_Y + i * 18, PILL_W, PILL_H, x, y)
end sub

' cup floor sits on the last interior pixel; the blit stops there so it cannot cover the rail
sub ui.launcher(x, y)
  ui.spr(SH_LAUNCH_X, SH_LAUNCH_Y, 36, 19, x - 16, y - 18)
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

' 4x7 digit glyph d (0-9) at art x,y
sub ui.dig4(x, y, d)
  if d < 0 or d > 9 then exit sub
  ui.spr(SH_DIG_X + d * DIG_W, SH_DIG_Y, DIG_W, DIG_H, x, y)
end sub

' hp value centred on cell (col,row)
sub ui.hpOn(col, row, hp)
  local x, y, cx, cy, t$, d0, d1
  if hp < 1 then exit sub
  cx = lay.wx + col * lay.cell + bd.dx(row)
  cy = lay.wy + row * lay.cell
  if hp < 10 then
    x = cx + (lay.cell - DIG_W) \ 2
    y = cy + (lay.cell - DIG_H) \ 2
    ui.dig4(x, y, hp)
  else
    d0 = hp \ 10
    d1 = hp mod 10
    x = cx + (lay.cell - 2 * DIG_W) \ 2
    y = cy + (lay.cell - DIG_H) \ 2
    ui.dig4(x, y, d0)
    ui.dig4(x + DIG_W, y, d1)
  end if
end sub

sub ui.ball(x, y, frame)
  ui.spr(SH_BALL_X + BALL_SZ * frame, SH_BALL_Y, BALL_SZ, BALL_SZ, x - BALL_SZ \ 2, y - BALL_SZ \ 2)
end sub

sub ui.cursorBall(x, y)
  ui.ball(x, y, (timer \ 120) mod 3)
end sub