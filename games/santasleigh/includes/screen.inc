' screen.inc - layout pick, asset pages, dirty rectangles (zero-flicker).

dim integer scr_mx, scr_my, scr_mw, scr_mh, scr_ca_s, scr_ca_x, scr_ca_y, scr_ca_w, scr_ca_h, scr_i

const PG_BACK = 1, PG_GAME = 2, PG_SHEET = 3, PG_TITLE = 4, PG_P7 = 5
const P7_NONE = 0, P7_SCORES = 1, P7_DIM = 2
dim scr.p7 = P7_NONE
dim scr.dirty = 0

const DR_MAX = 64
dim dr.x(DR_MAX - 1), dr.y(DR_MAX - 1), dr.w(DR_MAX - 1), dr.h(DR_MAX - 1)
dim dr.n = 0, scr.full = 0

dim float scr.oldMode
dim scr.W, scr.H, scr.sc, scr.lay, scr.ox, scr.oy, scr.stay

dim lay.mode, lay.W, lay.H, lay.sc, lay.aw, lay.ah, lay.res$
dim lay.gy, lay.vill_y, lay.fly_min, lay.fly_max
dim lay.mx, lay.my, lay.mw, lay.mh
dim lay.sx0, lay.sy0, lay.spw, lay.sph, lay.sgap, lay.sby

function scr.pickLayout(w, h)
  local i, best, bw, ba
  scr.stay = FALSE
  best = -1
  bw = 99999
  ba = 0
  for i = 0 to LAY_N - 1
    if lay.ws(i) = w and lay.hs(i) = h then
      scr.pickLayout = i
      exit function
    end if
  next i
  for i = 0 to LAY_N - 1
    if lay.ws(i) <= w and lay.hs(i) <= h and lay.ws(i) * lay.hs(i) > ba then
      best = i
      ba = lay.ws(i) * lay.hs(i)
    end if
  next i
  if best >= 0 then
    scr.stay = TRUE
    scr.pickLayout = best
    exit function
  end if
  for i = 0 to LAY_N - 1
    if lay.ws(i) >= w and lay.hs(i) >= h and lay.ws(i) < bw then
      best = i
      bw = lay.ws(i)
    end if
  next i
  if best < 0 then
    bw = 0
    for i = 0 to LAY_N - 1
      if lay.ws(i) > bw then
        best = i
        bw = lay.ws(i)
      end if
    next i
  end if
  scr.pickLayout = best
end function

sub scr.init()
  local i, cm, bits, low
  scr.oldMode = MM.INFO(MODE)
  cm = int(scr.oldMode)
  bits = cint((scr.oldMode - cm) * 100)
  i = scr.pickLayout(MM.HRES, MM.VRES)
  scr.lay = i
  lay.set(i)
  low = (bits < 16)
  if bits < 16 then bits = 16
  if scr.stay then
    if low then mode cm, bits
    page write 0
    cls C_BG
  else
    mode lay.mode, bits
  end if
  locate , , 0
  scr.sc = lay.sc
  scr.W = lay.aw * lay.sc
  scr.H = lay.ah * lay.sc
  scr.ox = (MM.HRES - scr.W) \ 2
  scr.oy = (MM.VRES - scr.H) \ 2
  if scr.ox < 0 then scr.ox = 0
  if scr.oy < 0 then scr.oy = 0
end sub

dim integer mg.l(1079), mg.r(1079)
sub scr.fillMargins()
  local j, y, c, cb, a, b
  if scr.ox = 0 and scr.oy = 0 then exit sub
  page write PG_GAME
  c = pixel(0, 0)
  cb = pixel(0, scr.H - 1)
  if scr.ox > 0 then
    for y = 0 to scr.H - 1
      a = pixel(0, y)
      b = pixel(6, y)
      if (b and 255) < (a and 255) then a = b
      mg.l(y) = a
      a = pixel(scr.W - 1, y)
      b = pixel(scr.W - 7, y)
      if (b and 255) < (a and 255) then a = b
      mg.r(y) = a
    next y
  end if
  page write 0
  if scr.oy > 0 then
    box 0, 0, MM.HRES, scr.oy, 1, c, c
    box 0, scr.oy + scr.H, MM.HRES, MM.VRES - scr.oy - scr.H, 1, cb, cb
    for j = 0 to MM.VRES - scr.oy - scr.H - 1
      blit 0, scr.H - 1, scr.ox, scr.oy + scr.H + j, scr.W, 1, PG_GAME
    next j
  end if
  if scr.ox > 0 then
    for y = 0 to scr.H - 1
      line 0, scr.oy + y, scr.ox - 1, scr.oy + y, 1, mg.l(y)
      line scr.ox + scr.W, scr.oy + y, MM.HRES - 1, scr.oy + y, 1, mg.r(y)
    next y
  end if
  page write PG_BACK
end sub

sub scr.loadAssets()
  page write PG_SHEET
  cls rgb(0, 0, 0)
  load png "gfx/sheet_" + lay.res$ + ".png", 0, 0
  page write PG_TITLE
  load png "gfx/title_" + lay.res$ + ".png", 0, 0
  page write PG_GAME
  load png "gfx/game_" + lay.res$ + ".png", 0, 0
  scr.useScores()
  scr.fillMargins()
  page write PG_BACK
end sub

sub scr.useScores()
  if scr.p7 = P7_SCORES then exit sub
  page write PG_P7
  load png "gfx/scores_" + lay.res$ + ".png", 0, 0
  page write PG_BACK
  scr.p7 = P7_SCORES
end sub

sub scr.useDim()
  local w, h, n, t
  if scr.p7 = P7_DIM then exit sub
  t = 8 * scr.sc
  page write PG_P7
  cls rgb(0, 0, 0)
  blit SH_DITHER_X * scr.sc, SH_DITHER_Y * scr.sc, 0, 0, t, t, PG_SHEET
  w = t
  do while w < scr.W
    n = min(w, scr.W - w)
    blit 0, 0, w, 0, n, t, PG_P7
    w = w + n
  loop
  h = t
  do while h < scr.H
    n = min(h, scr.H - h)
    blit 0, 0, 0, h, scr.W, n, PG_P7
    h = h + n
  loop
  page write PG_BACK
  scr.p7 = P7_DIM
end sub

sub scr.present()
  if scr.ox = 0 and scr.oy = 0 then
    page copy PG_BACK to 0
  else
    page write 0
    blit 0, 0, scr.ox, scr.oy, scr.W, scr.H, PG_BACK
  end if
  page write PG_BACK
  scr.dirty = FALSE
  scr.full = FALSE
  dr.n = 0
end sub

sub scr.mark(x0, y0, w0, h0)
  scr_mx = x0
  scr_my = y0
  scr_mw = w0
  scr_mh = h0
  if scr_mx < 0 then
    scr_mw = scr_mw + scr_mx
    scr_mx = 0
  end if
  if scr_my < 0 then
    scr_mh = scr_mh + scr_my
    scr_my = 0
  end if
  if scr_mx + scr_mw > scr.W then scr_mw = scr.W - scr_mx
  if scr_my + scr_mh > scr.H then scr_mh = scr.H - scr_my
  if scr_mw <= 0 or scr_mh <= 0 then exit sub
  scr.dirty = TRUE
  if scr.full then exit sub
  if dr.n >= DR_MAX then
    scr.full = TRUE
    exit sub
  end if
  dr.x(dr.n) = scr_mx
  dr.y(dr.n) = scr_my
  dr.w(dr.n) = scr_mw
  dr.h(dr.n) = scr_mh
  dr.n = dr.n + 1
end sub

sub scr.markA(x, y, w, h)
  scr.mark(x * scr.sc, y * scr.sc, w * scr.sc, h * scr.sc)
end sub

sub scr.markAll()
  scr.dirty = TRUE
  scr.full = TRUE
end sub

sub scr.flush()
  if scr.full then
    scr.present()
    exit sub
  end if
  page write 0
  for scr_i = 0 to dr.n - 1
    blit dr.x(scr_i), dr.y(scr_i), dr.x(scr_i) + scr.ox, dr.y(scr_i) + scr.oy, dr.w(scr_i), dr.h(scr_i), PG_BACK
  next scr_i
  page write PG_BACK
  dr.n = 0
  scr.dirty = FALSE
end sub

sub scr.copyA(x0, y0, w0, h0, pg)
  scr_ca_s = scr.sc
  scr_ca_x = x0 * scr_ca_s
  scr_ca_y = y0 * scr_ca_s
  scr_ca_w = w0 * scr_ca_s
  scr_ca_h = h0 * scr_ca_s
  if scr_ca_x < 0 then
    scr_ca_w = scr_ca_w + scr_ca_x
    scr_ca_x = 0
  end if
  if scr_ca_y < 0 then
    scr_ca_h = scr_ca_h + scr_ca_y
    scr_ca_y = 0
  end if
  if scr_ca_x + scr_ca_w > scr.W then scr_ca_w = scr.W - scr_ca_x
  if scr_ca_y + scr_ca_h > scr.H then scr_ca_h = scr.H - scr_ca_y
  if scr_ca_w <= 0 or scr_ca_h <= 0 then exit sub
  blit scr_ca_x, scr_ca_y, scr_ca_x, scr_ca_y, scr_ca_w, scr_ca_h, pg
end sub

sub scr.restore()
  local cm, bits
  on key 0
  settick 0, gm.onTick
  cm = int(scr.oldMode)
  bits = cint((scr.oldMode - cm) * 100)
  page write 0
  if bits > 0 then
    mode cm, bits
  else
    mode cm
  end if
  cls
  locate , , 1
end sub
