' intro.inc - title menu with ball cursor and difficulty pills.

const MENU_START = 0, MENU_DIFF = 1, MENU_SCORES = 2, MENU_QUIT = 3
dim menu.diff = DF_MEDIUM
dim menu.row = MENU_START

function intro.rowY(r)
  if r = MENU_START then intro.rowY = lay.my + 16
  if r = MENU_DIFF then intro.rowY = lay.my + 38
  if r = MENU_SCORES then intro.rowY = lay.my + 80
  if r = MENU_QUIT then intro.rowY = lay.my + 100
end function

sub intro.row(r)
  local x, w, ty, t$
  x = lay.mx
  w = lay.mw
  ty = intro.rowY(r)
  t$ = "START GAME"
  if r = MENU_DIFF then t$ = "DIFFICULTY"
  if r = MENU_SCORES then t$ = "HIGH SCORES"
  if r = MENU_QUIT then t$ = "QUIT"
  scr.copyA(x + 10, ty - 5, w - 20, 17, PG_TITLE)
  if r = menu.row then
    ui.bar(x + 10, ty - 5, w - 20)
    ui.cursorBall(x + 24, ty + 2)
    txt t$, x + 42, ty, F_CYAN
  else
    txt t$, x + 42, ty, F_WHITE
  end if
  scr.markA(x + 10, ty - 5, w - 20, 17)
end sub

sub intro.pills()
  local i
  scr.copyA(lay.mx + 10, lay.my + 52, lay.mw - 20, 18, PG_TITLE)
  for i = 0 to 2
    ui.pill(lay.mx + 12 + i * 66, lay.my + 54, i, i = menu.diff)
  next i
  scr.markA(lay.mx + 10, lay.my + 52, lay.mw - 20, 18)
end sub

sub intro.hints()
  scr.copyA(lay.mx + 10, lay.my + 72, lay.mw - 20, 12, PG_TITLE)
  txtC df.hint1$(menu.diff), lay.mx + lay.mw \ 2, lay.my + 72, df.style(menu.diff)
  txtC df.hint2$(menu.diff), lay.mx + lay.mw \ 2, lay.my + 82, F_GREY
  scr.markA(lay.mx + 10, lay.my + 72, lay.mw - 20, 14)
end sub

sub intro.prompt()
  local t$
  scr.copyA(lay.px, lay.py, lay.pw, lay.ph, PG_TITLE)
  txtC "PRESS ENTER TO START", lay.px + lay.pw \ 2, lay.py + 8, F_GOLD
  if hs.score(menu.diff, 0) > 0 then
    t$ = "BEST " + df.name$(menu.diff) + "  " + str$(hs.score(menu.diff, 0)) + "  L" + str$(hs.level(menu.diff, 0))
    txtC t$, lay.px + lay.pw \ 2, lay.py + 24, F_CREAM
  else
    txtC "NO " + df.name$(menu.diff) + " SCORES YET", lay.px + lay.pw \ 2, lay.py + 24, F_GREY
  end if
  scr.markA(lay.px, lay.py, lay.pw, lay.ph)
end sub

sub intro.draw()
  local r
  page copy PG_TITLE to PG_BACK
  page write PG_BACK
  for r = MENU_START to MENU_QUIT
    intro.row(r)
  next r
  intro.pills()
  intro.hints()
  intro.prompt()
  scr.present()
end sub

function intro.run()
  local k$, old, od, oh
  intro.draw()
  key.drain()
  do
    k$ = inkey$
    if k$ = "" then
      pause 5
    else
      old = menu.row
      od = menu.diff
      select case asc(k$)
        case K_UP
          menu.row = (menu.row + 3) mod 4
        case K_DOWN
          menu.row = (menu.row + 1) mod 4
        case K_LEFT
          menu.diff = max(DF_EASY, menu.diff - 1)
        case K_RIGHT
          menu.diff = min(DF_HARD, menu.diff + 1)
        case K_ESC, asc("q"), asc("Q")
          menu.row = MENU_QUIT
        case K_ENTER, K_LF
          if menu.row = MENU_DIFF then
            menu.diff = (menu.diff + 1) mod 3
          else
            intro.run = menu.row
            exit do
          end if
      end select
      oh = menu.diff <> od
      if menu.row <> old then
        intro.row(old)
        intro.row(menu.row)
      end if
      if oh then
        intro.pills()
        intro.hints()
        intro.prompt()
      end if
      if scr.dirty then scr.flush()
    end if
  loop
end function