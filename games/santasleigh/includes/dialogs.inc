' dialogs.inc - frosted-ice dialogs (Pause, Town Clear, Game Over, Name Entry, High Scores).
' All menus/dialogs use plain INKEY$ loops with immediate response.

sub dlg.dim()
  scr.useDim()
  page write PG_BACK
  blit 0, 0, 0, 0, scr.W, scr.H, PG_P7, 4
end sub

function dlg.pause()
  local x, y, cx, k$
  dlg.dim()
  x = ui.dialog("dlg_pause", DLG_PAUSE_W, DLG_PAUSE_H)
  y = ui.py
  cx = x + DLG_PAUSE_W \ 2
  txtC "* PAUSED *", cx, y + 16, F_GOLD
  af x + 18, y + 32, DLG_PAUSE_W - 36, 1, C_ICE3
  txt "UP/DOWN:",    x + 26, y + 46, F_ICE
  txt "HEIGHT",      x + 148, y + 46, F_CREAM
  txt "LEFT/RIGHT:", x + 26, y + 64, F_ICE
  txt "SPEED",       x + 148, y + 64, F_CREAM
  txt "SPACE:",      x + 26, y + 82, F_ICE
  txt "DROP GIFT",   x + 148, y + 82, F_CREAM
  txt "ESC / P:",    x + 26, y + 100, F_ICE
  txt "RESUME",      x + 148, y + 100, F_CREAM
  txt "Q:",          x + 26, y + 118, F_ICE
  txt "QUIT TO MENU", x + 148, y + 118, F_RED
  af x + 18, y + 136, DLG_PAUSE_W - 36, 1, C_ICE3
  txtC "SILENT MODE FOR JUKE", cx, y + 144, F_DIM
  scr.present()
  key.drain()
  do
    k$ = inkey$
    if k$ <> "" then
      if key.isQuit(k$) then
        dlg.pause = TRUE
        exit function
      elseif key.isPause(k$) or key.isEnter(k$) or k$ = chr$(K_SPACE) then
        dlg.pause = FALSE
        exit function
      end if
    end if
    pause 10
  loop
end function

sub dlg.townClear(town, sc, acc, bestSt)
  local x, y, cx, k$
  dlg.dim()
  x = ui.dialog("dlg_clear", DLG_CLEAR_W, DLG_CLEAR_H)
  y = ui.py
  cx = x + DLG_CLEAR_W \ 2
  txtC "* TOWN " + str$(town) + " CLEAR! *", cx, y + 16, F_GOLD
  af x + 18, y + 32, DLG_CLEAR_W - 36, 1, C_ICE3
  txt "SCORE:",       x + 34, y + 48, F_ICE
  txtR str$(sc),      x + DLG_CLEAR_W - 34, y + 48, F_GOLD
  txt "ACCURACY:",    x + 34, y + 70, F_ICE
  txtR str$(acc) + "%", x + DLG_CLEAR_W - 34, y + 70, F_CREAM
  txt "BEST STREAK:", x + 34, y + 92, F_ICE
  txtR str$(bestSt),  x + DLG_CLEAR_W - 34, y + 92, F_GREEN
  af x + 18, y + 116, DLG_CLEAR_W - 36, 1, C_ICE3
  txtC "NEXT TOWN AWAITS...", cx, y + 126, F_CREAM
  txtC "PRESS ENTER TO FLY", cx, y + 144, F_GOLD
  scr.present()
  key.drain()
  do
    k$ = inkey$
    if k$ <> "" then
      if key.isEnter(k$) or k$ = chr$(K_SPACE) or key.isPause(k$) then exit do
    end if
    pause 10
  loop
end sub

sub dlg.gameOver(reason$, town, sc, acc, bestSt)
  local x, y, cx, k$
  dlg.dim()
  x = ui.dialog("dlg_over", DLG_OVER_W, DLG_OVER_H)
  y = ui.py
  cx = x + DLG_OVER_W \ 2
  txtC "* GAME OVER *", cx, y + 16, F_RED
  txtC reason$, cx, y + 34, F_CREAM
  af x + 18, y + 50, DLG_OVER_W - 36, 1, C_ICE3
  txt "TOWN REACHED:", x + 32, y + 64, F_ICE
  txtR str$(town),     x + DLG_OVER_W - 32, y + 64, F_CREAM
  txt "FINAL SCORE:",  x + 32, y + 84, F_ICE
  txtR str$(sc),       x + DLG_OVER_W - 32, y + 84, F_GOLD
  txt "ACCURACY:",     x + 32, y + 104, F_ICE
  txtR str$(acc) + "%", x + DLG_OVER_W - 32, y + 104, F_CREAM
  txt "BEST STREAK:",  x + 32, y + 124, F_ICE
  txtR str$(bestSt),   x + DLG_OVER_W - 32, y + 124, F_GREEN
  af x + 18, y + 144, DLG_OVER_W - 36, 1, C_ICE3
  txtC "PRESS ENTER TO CONTINUE", cx, y + 158, F_GOLD
  scr.present()
  key.drain()
  do
    k$ = inkey$
    if k$ <> "" then
      if key.isEnter(k$) or k$ = chr$(K_SPACE) or key.isPause(k$) or key.isQuit(k$) then exit do
    end if
    pause 10
  loop
end sub

function dlg.nameEntry$(diff, sc)
  local x, y, cx, k$, nm$, c
  nm$ = ""
  dlg.dim()
  x = ui.dialog("dlg_name", DLG_NAME_W, DLG_NAME_H)
  y = ui.py
  cx = x + DLG_NAME_W \ 2
  key.drain()
  do
    af x + 16, y + 14, DLG_NAME_W - 32, DLG_NAME_H - 28, C_ICE0
    txtC "* NEW HIGH SCORE! *", cx, y + 18, F_GOLD
    txtC df.name$(diff) + "  -  " + str$(sc), cx, y + 38, df.style(diff)
    txtC "ENTER YOUR NAME:", cx, y + 64, F_ICE
    af cx - 58, y + 84, 116, 22, C_ICE1
    af cx - 58, y + 84, 116, 1, C_ICE4
    af cx - 58, y + 105, 116, 1, C_ICE3
    txtC nm$ + "_", cx, y + 91, F_GOLD
    txtC "ENTER TO SAVE", cx, y + 126, F_DIM
    scr.present()
    do
      k$ = inkey$
      if k$ <> "" then exit do
      pause 10
    loop
    c = asc(k$)
    if key.isEnter(k$) then
      if nm$ = "" then nm$ = "SANTA"
      dlg.nameEntry$ = nm$
      exit function
    elseif c = K_BKSP or c = K_DEL then
      if len(nm$) > 0 then nm$ = left$(nm$, len(nm$) - 1)
    elseif c = K_ESC then
      dlg.nameEntry$ = "SANTA"
      exit function
    elseif len(nm$) < 8 then
      k$ = ucase$(k$)
      c = asc(k$)
      if (c >= 65 and c <= 90) or (c >= 48 and c <= 57) or k$ = "-" then
        nm$ = nm$ + k$
      end if
    end if
  loop
end function

sub dlg.scores(hiDiff, hiRow)
  local d, i, px, ry, k$, st
  scr.useScores()
  page copy PG_P7 to PG_BACK
  page write PG_BACK
  for d = 0 to 2
    px = lay.sx0 + d * (lay.spw + lay.sgap)
    ' Column headers aligned cleanly inside frosted panel
    txtR "#",     px + 22, lay.sy0 + 21, F_ICE
    txt  "NAME",  px + 28, lay.sy0 + 21, F_ICE
    txtR "LV",    px + lay.spw - 64, lay.sy0 + 21, F_ICE
    txtR "SCORE", px + lay.spw - 10, lay.sy0 + 21, F_ICE
    for i = 0 to HS_N - 1
      ry = lay.sy0 + 38 + i * 19
      if d = hiDiff and i = hiRow then
        af px + 6, ry - 2, lay.spw - 12, 13, C_ICE2
        af px + 6, ry - 2, 3, 13, C_GLD4
      end if
      if hs.s(d, i) > 0 then
        st = F_CREAM
        if i = 0 then st = F_GOLD
        if d = hiDiff and i = hiRow then st = F_GOLD
        txtR str$(i + 1),          px + 22, ry, F_ICE
        txt  hs.n$(d, i),          px + 28, ry, st
        txtR str$(hs.lv(d, i)),    px + lay.spw - 64, ry, F_DIM
        txtR str$(hs.s(d, i)),     px + lay.spw - 10, ry, st
      else
        txtR str$(i + 1),          px + 22, ry, F_DIM
        txt  "---",                px + 28, ry, F_DIM
        txtR "-",                  px + lay.spw - 64, ry, F_DIM
        txtR "-",                  px + lay.spw - 10, ry, F_DIM
      end if
    next i
  next d
  txtC "ESC - BACK TO MENU", lay.aw \ 2, lay.sby + 7, F_ICE
  scr.present()
  key.drain()
  do
    k$ = inkey$
    if k$ <> "" then
      if key.isPause(k$) or key.isEnter(k$) or k$ = chr$(K_SPACE) or key.isQuit(k$) then exit do
    end if
    pause 10
  loop
end sub
