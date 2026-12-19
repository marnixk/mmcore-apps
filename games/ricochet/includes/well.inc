' well.inc - 9x15 grid, level fill, drawing on PG_WELL.

dim bd.typ(LAY_COLS - 1, 14), bd.hp(LAY_COLS - 1, 14), bd.dir(LAY_COLS - 1, 14), bd.hits(LAY_COLS - 1, 14), bd.dx(14)
const DRIFT_MAX = 5
dim bd.dirty = TRUE, bd.lvl = 1, bd.drift = -1

function bd.inWell(c, r)
  bd.inWell = (c >= 0 and c < lay.cols and r >= 0 and r < lay.rows)
end function

sub bd.clear()
  local c, r
  for r = 0 to lay.rows - 1
    for c = 0 to lay.cols - 1
      bd.typ(c, r) = T_EMPTY
      bd.hp(c, r) = 0
      bd.dir(c, r) = 0
      bd.hits(c, r) = 0
    next c
  next r
  for r = 0 to lay.rows - 1
    bd.dx(r) = 0
  next r
  bd.dirty = TRUE
end sub

function bd.countBlocks()
  local c, r, n = 0
  for r = 0 to lay.rows - 1
    for c = 0 to lay.cols - 1
      if bd.typ(c, r) = T_BLOCK and bd.hp(c, r) > 0 then n = n + 1
    next c
  next r
  bd.countBlocks = n
end function

function bd.tier(hp, balls)
  local r
  r = (hp * 100) \ max(1, balls)
  if r <= 25 then
    bd.tier = 0
  elseif r <= 50 then
    bd.tier = 1
  elseif r <= 75 then
    bd.tier = 2
  elseif r <= 100 then
    bd.tier = 3
  elseif r <= 150 then
    bd.tier = 4
  else
    bd.tier = 5
  end if
  if bd.tier > 5 then bd.tier = 5
end function

' Next horizontal offset of a drifting row. The row only moves within the free
' space left and right of its blocks (never more than DRIFT_MAX pixels), so no
' block ever overlaps the well border. cur below the allowed range restarts at the left limit.
function bd.nextDx(r, cur)
  local c, c0, c1, lo, hi, nd
  c0 = lay.cols
  c1 = -1
  for c = 0 to lay.cols - 1
    if bd.typ(c, r) <> T_EMPTY then
      if c < c0 then c0 = c
      c1 = c
    end if
  next c
  if c1 < 0 then
    bd.nextDx = 0
    exit function
  end if
  lo = -(c0 * lay.cell)
  hi = (lay.cols - 1 - c1) * lay.cell
  if lo < -DRIFT_MAX - 1 then lo = -DRIFT_MAX - 1
  if hi > DRIFT_MAX then hi = DRIFT_MAX
  if cur < lo or cur > hi then
    nd = lo
  else
    nd = cur + 5
  end if
  if nd > hi then nd = lo
  bd.nextDx = nd
end function

function bd.maxHp(level)
  bd.maxHp = 4 + (level - 1) + (level - 1) \ 3
end function

function bd.rollHp(level, diff)
  local m, h
  m = bd.maxHp(level)
  h = 1 + int(rnd * m)
  h = (h * df.hpPct(diff)) \ 100
  if h < 1 then h = 1
  if h > 28 then h = 28
  bd.rollHp = h
end function

sub bd.putBlock(c, r, level, diff)
  local h, jit
  if c < 0 or c >= lay.cols or r < 0 or r >= lay.kill_row then exit sub
  jit = (c * 2 + r) mod 4
  if level <= 2 then jit = (c + r) mod 2
  h = bd.rollHp(level, diff) + jit
  if h > 28 then h = 28
  bd.typ(c, r) = T_BLOCK
  bd.hp(c, r) = h
end sub

sub bd.fillLevel(level, diff)
  local c, r, pat, rows, roll, hasPlus
  bd.lvl = level
  bd.clear()
  for r = 0 to lay.rows - 1
    bd.dx(r) = 0
  next r
  pat = (level - 1) mod 4
  rows = min(lay.kill_row - 1, 3 + level \ 3)
  bd.drift = -1
  for r = 0 to rows - 1
    for c = 0 to lay.cols - 1
      if pat = 0 then
        if (r = 0 and c <> 2 and c <> lay.cols - 3) or c = 0 or c = lay.cols - 1 or (r = 2 and c <> lay.cols \ 2) then bd.putBlock(c, r, level, diff)
      elseif pat = 1 then
        if (c + r) mod 2 = 0 then bd.putBlock(c, r, level, diff)
      elseif pat = 2 then
        if c mod 2 = 0 and r <> 1 then bd.putBlock(c, r, level, diff)
      else
        if int(rnd * 100) < 52 then bd.putBlock(c, r, level, diff)
      end if
    next c
  next r
  if rows > 2 then
    bd.drift = 2
    bd.dx(2) = bd.nextDx(2, -5)
  end if
  hasPlus = FALSE
  for r = 0 to rows - 1
    c = int(rnd * lay.cols)
    roll = int(rnd * 100)
    if roll < 18 then
      bd.typ(c, r) = T_WEDGE
      bd.dir(c, r) = int(rnd * 4)
      bd.hp(c, r) = 0
    elseif roll < 28 then
      bd.typ(c, r) = T_PRISM
      bd.hp(c, r) = 0
    elseif roll < 44 then
      bd.typ(c, r) = T_PLUS
      bd.hp(c, r) = 0
      hasPlus = TRUE
    end if
  next r
  if not hasPlus then
    c = lay.cols \ 2
    r = rows - 1
    bd.typ(c, r) = T_PLUS
    bd.hp(c, r) = 0
  end if
  bd.dirty = TRUE
end sub

sub bd.spawnTopRow(level, diff)
  local c, roll, blkPct, plusPct
  blkPct = min(48, 28 + (level - 1) * 4)
  if level <= 5 then
    plusPct = 8
  elseif level <= 10 then
    plusPct = 5
  else
    plusPct = 3
  end if
  for c = 0 to lay.cols - 1
    roll = int(rnd * 100)
    if roll < blkPct then
      bd.typ(c, 0) = T_BLOCK
      bd.hp(c, 0) = bd.rollHp(level, diff)
    elseif roll < blkPct + 6 then
      bd.typ(c, 0) = T_WEDGE
      bd.dir(c, 0) = int(rnd * 4)
    elseif roll < blkPct + 9 then
      bd.typ(c, 0) = T_PRISM
    elseif roll < blkPct + 9 + plusPct then
      bd.typ(c, 0) = T_PLUS
    else
      bd.typ(c, 0) = T_EMPTY
    end if
  next c
  bd.dirty = TRUE
end sub

sub bd.dropRows()
  local c, r
  for r = lay.rows - 1 to 1 step -1
    bd.dx(r) = bd.dx(r - 1)
    for c = 0 to lay.cols - 1
      bd.typ(c, r) = bd.typ(c, r - 1)
      bd.hp(c, r) = bd.hp(c, r - 1)
      bd.dir(c, r) = bd.dir(c, r - 1)
      bd.hits(c, r) = bd.hits(c, r - 1)
    next c
  next r
  bd.dx(0) = 0
  for c = 0 to lay.cols - 1
    bd.typ(c, 0) = T_EMPTY
    bd.hp(c, 0) = 0
    bd.dir(c, 0) = 0
    bd.hits(c, 0) = 0
  next c
  bd.dirty = TRUE
end sub

' sheet order TL, TR, BL, BR. Clockwise on screen is TL, TR, BR, BL.
function bd.rotCW(d)
  if d = 0 then
    bd.rotCW = 1
  elseif d = 1 then
    bd.rotCW = 3
  elseif d = 3 then
    bd.rotCW = 2
  else
    bd.rotCW = 0
  end if
end function

sub bd.wedgeHit(c, r)
  bd.hits(c, r) = bd.hits(c, r) + 1
  if bd.hits(c, r) < 8 then exit sub
  bd.hits(c, r) = 0
  bd.dir(c, r) = bd.rotCW(bd.dir(c, r))
  bd.dirty = TRUE
end sub

sub bd.hitBlock(c, r)
  if bd.typ(c, r) <> T_BLOCK then exit sub
  bd.hp(c, r) = bd.hp(c, r) - 1
  if bd.hp(c, r) <= 0 then
    bd.typ(c, r) = T_EMPTY
    bd.hp(c, r) = 0
  end if
  bd.dirty = TRUE
end sub

sub bd.drawCell(c, r)
  local x, y, t, ti
  x = lay.wx + c * lay.cell + bd.dx(r)
  y = lay.wy + r * lay.cell
  t = bd.typ(c, r)
  if t = T_EMPTY then
    scr.copyA(x, y, lay.cell, lay.cell, PG_GAME)
    exit sub
  end if
  if t = T_BLOCK then
    ti = bd.tier(bd.hp(c, r), max(1, gm.ballsRef))
    ui.spr(SH_BLK_X + ti * lay.cell, SH_BLK_Y, lay.cell, lay.cell, x, y)
    ui.hpOn(c, r, bd.hp(c, r))
  elseif t = T_WEDGE then
    ui.spr(SH_WEDGE_X + bd.dir(c, r) * lay.cell, SH_WEDGE_Y, lay.cell, lay.cell, x, y)
  elseif t = T_PRISM then
    ui.spr(SH_PRISM_X, SH_PRISM_Y, lay.cell, lay.cell, x, y)
  elseif t = T_PLUS then
    ui.spr(SH_PLUS_X, SH_PLUS_Y, lay.cell, lay.cell, x, y)
  end if
end sub

sub bd.redrawAll()
  local c, r
  page write PG_WELL
  scr.copyA(lay.fx, lay.fy, lay.cols * lay.cell + 2 * lay.th, lay.rows * lay.cell + 2 * lay.th, PG_GAME)
  for r = 0 to lay.rows - 1
    for c = 0 to lay.cols - 1
      if bd.typ(c, r) <> T_EMPTY then bd.drawCell(c, r)
    next c
  next r
  bd.dirty = FALSE
end sub

sub bd.blitWell()
  local w, h
  w = lay.cols * lay.cell + 2 * lay.th
  h = lay.rows * lay.cell + 2 * lay.th
  page write PG_BACK
  blit lay.fx * scr.sc, lay.fy * scr.sc, lay.fx * scr.sc, lay.fy * scr.sc, w * scr.sc, h * scr.sc, PG_WELL
  scr.markA(lay.fx, lay.fy, w, h)
end sub