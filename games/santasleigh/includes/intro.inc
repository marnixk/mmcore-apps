' intro.inc - Alpine Twilight title screen & menu (plain INKEY$ loop).

const MENU_START = 0, MENU_DIFF = 1, MENU_SCORES = 2, MENU_EXIT = 3
dim menu.sel = 0
dim menu.diff = DF_MEDIUM

sub intro.draw()
  local cx, mx, my, mw, y0, i, st, lbl$
  page copy PG_TITLE to PG_BACK
  page write PG_BACK
  mx = lay.mx : my = lay.my : mw = lay.mw
  cx = mx + mw \ 2
  y0 = my + 16
  for i = 0 to 3
    if i = menu.sel then
      ui.bar(mx + 12, y0 + i * 23 - 3, mw - 24)
      txt ">", mx + 20, y0 + i * 23, F_GOLD
    end if
    st = F_CREAM
    if i = menu.sel then st = F_GOLD
    select case i
      case MENU_START
        txtC "START", cx, y0 + i * 23, st
      case MENU_DIFF
        lbl$ = "DIFFICULTY: " + df.name$(menu.diff)
        txtC lbl$, cx, y0 + i * 23, df.style(menu.diff)
      case MENU_SCORES
        txtC "HIGH SCORES", cx, y0 + i * 23, st
      case MENU_EXIT
        txtC "QUIT", cx, y0 + i * 23, st
    end select
  next i
  scr.present()
end sub

function intro.run()
  local k$, c
  intro.draw()
  key.drain()
  do
    k$ = inkey$
    if k$ <> "" then
      c = asc(k$)
      if c = K_UP then
        menu.sel = (menu.sel + 3) mod 4
        intro.draw()
      elseif c = K_DOWN then
        menu.sel = (menu.sel + 1) mod 4
        intro.draw()
      elseif c = K_LEFT and menu.sel = MENU_DIFF then
        menu.diff = (menu.diff + 2) mod 3
        intro.draw()
      elseif c = K_RIGHT and menu.sel = MENU_DIFF then
        menu.diff = (menu.diff + 1) mod 3
        intro.draw()
      elseif key.isEnter(k$) or k$ = chr$(K_SPACE) then
        if menu.sel = MENU_DIFF then
          menu.diff = (menu.diff + 1) mod 3
          intro.draw()
        else
          intro.run = menu.sel
          exit function
        end if
      elseif key.isQuit(k$) or c = K_ESC then
        intro.run = MENU_EXIT
        exit function
      end if
    end if
    pause 10
  loop
end function
