' well.inc - 7x15 grid, level fill, drawing on PG_WELL.

dim bd.typ(6, 14), bd.hp(6, 14), bd.dir(6, 14)
dim bd.dirty = TRUE, bd.lvl = 1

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
    next c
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

sub bd.fillLevel(level, diff)
  local c, r, roll, t
  bd.lvl = level
  bd.clear()
  for r = 0 to min(lay.rows - 2, 4 + level \ 2)
    for c = 0 to lay.cols - 1
      roll = int(rnd * 100)
      if roll < 72 then
        bd.typ(c, r) = T_BLOCK
        bd.hp(c, r) = bd.rollHp(level, diff)
      elseif roll < 78 then
        bd.typ(c, r) = T_WEDGE
        bd.dir(c, r) = int(rnd * 4)
      elseif roll < 82 then
        bd.typ(c, r) = T_PRISM
      elseif roll < 86 then
        bd.typ(c, r) = T_PLUS
      end if
    next c
  next r
  bd.dirty = TRUE
end sub

sub bd.spawnTopRow(level, diff)
  local c, roll
  for c = 0 to lay.cols - 1
    roll = int(rnd * 100)
    if roll < 68 then
      bd.typ(c, 0) = T_BLOCK
      bd.hp(c, 0) = bd.rollHp(level, diff)
    elseif roll < 74 then
      bd.typ(c, 0) = T_WEDGE
      bd.dir(c, 0) = int(rnd * 4)
    elseif roll < 77 then
      bd.typ(c, 0) = T_PRISM
    elseif roll < 80 then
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
    for c = 0 to lay.cols - 1
      bd.typ(c, r) = bd.typ(c, r - 1)
      bd.hp(c, r) = bd.hp(c, r - 1)
      bd.dir(c, r) = bd.dir(c, r - 1)
    next c
  next r
  for c = 0 to lay.cols - 1
    bd.typ(c, 0) = T_EMPTY
    bd.hp(c, 0) = 0
  next c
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
  x = lay.wx + c * lay.cell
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
  scr.copyA(lay.fx, lay.fy, lay.cols * lay.cell + 2 * lay.th, lay.rows * lay.cell + lay.th, PG_GAME)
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
  h = lay.rows * lay.cell + lay.th + 24
  page write PG_BACK
  blit lay.fx * scr.sc, lay.fy * scr.sc, lay.fx * scr.sc, lay.fy * scr.sc, w * scr.sc, h * scr.sc, PG_WELL
  scr.markA(lay.fx, lay.fy, w, h)
end sub