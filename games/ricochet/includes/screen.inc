' screen.inc - layout pick, asset pages, dirty rectangles (tronix-style).

dim integer scr_mark_x, scr_mark_y, scr_mark_w, scr_mark_h, scr_copyA_s, scr_copyA_x, scr_copyA_y, scr_copyA_w, scr_copyA_h, scr_i

const PG_BACK = 1, PG_WELL = 2, PG_GAME = 3, PG_SHEET = 4, PG_TITLE = 5, PG_P7 = 6
const P7_NONE = 0, P7_SCORES = 1, P7_DIM = 2
dim scr.p7 = P7_NONE
dim scr.dirty = 0

const DR_MAX = 32
dim dr.x(DR_MAX - 1), dr.y(DR_MAX - 1), dr.w(DR_MAX - 1), dr.h(DR_MAX - 1)
dim dr.n = 0, scr.full = 0

dim float scr.oldMode
dim scr.W, scr.H, scr.sc, scr.lay

dim lay.mode, lay.W, lay.H, lay.sc, lay.aw, lay.ah, lay.res$
dim lay.cols, lay.rows, lay.cell, lay.th, lay.fx, lay.fy, lay.wx, lay.wy, lay.floor_y, lay.kill_row
dim lay.lx, lay.ly
dim lay.mx, lay.my, lay.mw, lay.mh, lay.px, lay.py, lay.pw, lay.ph
dim lay.sx, lay.sy, lay.sw, lay.sh, lay.sstep

function scr.pickLayout(w, h)
  local i, best, bw
  best = -1
  bw = 99999
  for i = 0 to LAY_N - 1
    if lay.ws(i) = w and lay.hs(i) = h then
      scr.pickLayout = i
      exit function
    end if
  next i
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
  local i, cm, bits
  scr.oldMode = MM.INFO(MODE)
  cm = int(scr.oldMode)
  bits = cint((scr.oldMode - cm) * 100)
  i = scr.pickLayout(MM.HRES, MM.VRES)
  scr.lay = i
  lay.set(i)
  if bits < 16 then bits = 16
  mode lay.mode, bits
  locate , , 0
  scr.W = MM.HRES
  scr.H = MM.VRES
  scr.sc = lay.sc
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
  page copy PG_BACK to 0
  page write PG_BACK
  scr.dirty = FALSE
  scr.full = FALSE
  dr.n = 0
end sub

sub scr.mark(x0, y0, w0, h0)
  scr_mark_x = x0
  scr_mark_y = y0
  scr_mark_w = w0
  scr_mark_h = h0
  if scr_mark_x < 0 then
    scr_mark_w = scr_mark_w + scr_mark_x
    scr_mark_x = 0
  end if
  if scr_mark_y < 0 then
    scr_mark_h = scr_mark_h + scr_mark_y
    scr_mark_y = 0
  end if
  if scr_mark_x + scr_mark_w > scr.W then scr_mark_w = scr.W - scr_mark_x
  if scr_mark_y + scr_mark_h > scr.H then scr_mark_h = scr.H - scr_mark_y
  if scr_mark_w <= 0 or scr_mark_h <= 0 then exit sub
  scr.dirty = TRUE
  if scr.full then exit sub
  if dr.n >= DR_MAX then
    scr.full = TRUE
    exit sub
  end if
  dr.x(dr.n) = scr_mark_x
  dr.y(dr.n) = scr_mark_y
  dr.w(dr.n) = scr_mark_w
  dr.h(dr.n) = scr_mark_h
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
    blit dr.x(scr_i), dr.y(scr_i), dr.x(scr_i), dr.y(scr_i), dr.w(scr_i), dr.h(scr_i), PG_BACK
  next scr_i
  page write PG_BACK
  dr.n = 0
  scr.dirty = FALSE
end sub

sub scr.copyA(x0, y0, w0, h0, pg)
  scr_copyA_s = scr.sc
  scr_copyA_x = x0 * scr_copyA_s
  scr_copyA_y = y0 * scr_copyA_s
  scr_copyA_w = w0 * scr_copyA_s
  scr_copyA_h = h0 * scr_copyA_s
  if scr_copyA_x < 0 then
    scr_copyA_w = scr_copyA_w + scr_copyA_x
    scr_copyA_x = 0
  end if
  if scr_copyA_y < 0 then
    scr_copyA_h = scr_copyA_h + scr_copyA_y
    scr_copyA_y = 0
  end if
  if scr_copyA_x + scr_copyA_w > scr.W then scr_copyA_w = scr.W - scr_copyA_x
  if scr_copyA_y + scr_copyA_h > scr.H then scr_copyA_h = scr.H - scr_copyA_y
  if scr_copyA_w <= 0 or scr_copyA_h <= 0 then exit sub
  blit scr_copyA_x, scr_copyA_y, scr_copyA_x, scr_copyA_y, scr_copyA_w, scr_copyA_h, pg
end sub

sub scr.restore()
  local m, b
  m = int(scr.oldMode)
  b = cint((scr.oldMode - m) * 100)
  page write 0
  if b = 8 or b = 12 or b = 16 or b = 32 then
    mode m, b
  else
    mode m
  end if
end sub