' dialogs.inc - pause, level up, game over, high-score table.

sub dlg.dim()
  page copy PG_P7 to PG_BACK, B
  page write PG_BACK
end sub

function dlg.pause()
  local x, k$
  scr.useDim()
  dlg.dim()
  x = ui.dialog("pause", PAUSE_W, PAUSE_H)
  scr.present()
  dlg.pause = FALSE
  do
    k$ = inkey$
    if k$ = "" then
      pause 5
    elseif key.isPause(k$) then
      exit do
    elseif key.isQuit(k$) then
      dlg.pause = TRUE
      exit do
    end if
  loop
end function

sub dlg.waitEnter()
  local k$
  do
    k$ = inkey$
    if k$ = "" then pause 5
  loop until key.isEnter(k$) or k$ = chr$(K_ESC) or k$ = " " or key.isQuit(k$)
end sub

sub dlg.levelUp()
  local x, y, w, h, rx
  scr.useDim()
  dlg.dim()
  w = LEVEL_W
  h = LEVEL_H
  x = ui.dialog("clear", w, h)
  y = ui.py
  rx = x + w - 36
  txtR str$(gm.hits), rx, y + 52, F_CYAN
  txtR str$(gm.score), rx, y + 68, F_WHITE
  txtC "LEVEL " + str$(gm.level + 1), x + w \ 2, y + h - 28, F_GOLD
  scr.present()
  pause 350
  key.drain()
  dlg.waitEnter()
end sub

sub dlg.slots(bx, by, n$, cur)
  local i, sx
  ui.spr(SH_NB_X, SH_NB_Y, NB_W, NB_H, bx, by)
  for i = 0 to HS_MAXNAME - 1
    sx = bx + 8 + i * 12
    if i < len(n$) then
      txt mid$(n$, i + 1, 1), sx + 2, by + 6, F_HOT
    elseif i = len(n$) and cur then
      af sx + 1, by + 5, 9, 11, C_C2
    end if
    if i <= len(n$) then
      af sx + 1, by + 17, 9, 1, C_C1
    else
      af sx + 1, by + 17, 9, 1, C_S2
    end if
  next i
end sub

sub dlg.nameShow(bx, by, n$, cur)
  dlg.slots(bx, by, n$, cur)
  scr.markA(bx, by, NB_W, NB_H)
  scr.flush()
end sub

sub dlg.gameOver()
  local x, y, w, h, cx, rk, k, k$, n$, cur, tb, bx, by, rx
  cur = TRUE
  rk = hs.rank(gm.diff, gm.score)
  scr.useDim()
  dlg.dim()
  w = OVER_W
  h = OVER_H
  x = ui.dialog("over", w, h)
  y = ui.py
  cx = x + w \ 2
  rx = x + w - 36
  txtR str$(gm.score), rx, y + 42, F_WHITE
  txtR str$(gm.level), rx, y + 57, F_WHITE
  txtR str$(gm.ballsRef), rx, y + 72, F_CREAM
  bx = x + (w - NB_W) \ 2
  by = y + 138
  if rk >= 0 then
    txtC "NEW HIGH SCORE! RANK " + str$(rk + 1), cx, y + 102, F_ORANGE
    dlg.slots(bx, by, "", TRUE)
  else
    txtC "NO HIGH SCORE THIS TIME", cx, y + 110, F_GREY
  end if
  scr.present()
  pause 500
  key.drain()
  if rk < 0 then
    dlg.waitEnter()
    exit sub
  end if
  n$ = ""
  tb = timer
  do
    k$ = inkey$
    if k$ = "" then
      if timer - tb > 400 then
        cur = not cur
        tb = timer
        dlg.nameShow(bx, by, n$, cur)
      end if
      pause 5
    else
      k = asc(k$)
      if key.isEnter(k$) or k = K_ESC then exit do
      if (k = K_BKSP or k = K_DEL or k = K_LEFT) and len(n$) > 0 then
        n$ = left$(n$, len(n$) - 1)
      elseif k >= 32 and k < 127 and len(n$) < HS_MAXNAME then
        n$ = n$ + ucase$(mid$(k$, 1, 1))
        if instr("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -", mid$(n$, len(n$), 1)) = 0 then
          n$ = left$(n$, len(n$) - 1)
        end if
        if left$(n$, 1) = " " then n$ = mid$(n$, 2)
      end if
      cur = TRUE
      tb = timer
      dlg.nameShow(bx, by, n$, cur)
    end if
  loop
  if n$ = "" then n$ = "PLAYER"
  hs.insert(gm.diff, rk, n$, gm.score, gm.level)
  hs.save()
  dlg.scores(gm.diff, rk)
end sub

sub dlg.scores(hlLv, hlRank)
  local hy, ry, i, l, st, rs, colx(2), pw, gap, x0, rxRank, xName, rxLvl, rxScore
  scr.useScores()
  page copy PG_P7 to PG_BACK
  page write PG_BACK
  pw = 204
  if lay.aw < 640 then pw = (lay.aw - 24) \ 3
  gap = 6
  x0 = (lay.aw - (3 * pw + 2 * gap)) \ 2
  colx(0) = x0
  colx(1) = x0 + pw + gap
  colx(2) = x0 + 2 * (pw + gap)
  for l = 0 to 2
    rxRank = colx(l) + 26
    xName = colx(l) + 32
    rxLvl = colx(l) + pw - 78
    rxScore = colx(l) + pw - 10
    hy = lay.sy + 30
    txtR "#", rxRank, hy, F_DIM
    txt "NAME", xName, hy, F_DIM
    txtR "LV", rxLvl, hy, F_DIM
    txtR "SCORE", rxScore, hy, F_DIM
    for i = 0 to 9
      ry = lay.sy + 48 + i * lay.sstep
      if l = hlLv and i = hlRank then ui.bar(colx(l) + 6, ry - 4, pw - 12)
      st = F_WHITE
      if i = 0 then st = F_GOLD
      if l = hlLv and i = hlRank then st = F_HOT
      rs = F_GREY
      if i = 0 or (l = hlLv and i = hlRank) then rs = st
      txtR str$(i + 1), rxRank, ry, rs
      if hs.score(l, i) > 0 then
        txt left$(hs.name$(l, i), HS_MAXNAME), xName, ry, st
        txtR str$(hs.level(l, i)), rxLvl, ry, rs
        txtR str$(hs.score(l, i)), rxScore, ry, st
      else
        txt "---", xName, ry, F_DIM
      end if
    next i
  next l
  scr.present()
  key.drain()
  dlg.waitEnter()
end sub