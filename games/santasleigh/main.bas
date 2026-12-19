'
'   SANTA'S SLEIGH - mmcore edition (Alpine Twilight)
'
'   Fly Santa's sleigh across a scrolling snowy alpine village on Christmas Eve,
'   lead your gift drops into glowing chimneys through shifting wind, dodge tall
'   pines, steeples and rising soot, and grab milk & cookies to restore sleigh bells.
'   Completely silent by default (plays nicely with JUKE).
'
'   Run from its own folder:  RUN "main.bas"
'   High scores live in C:/.santasleigh (top 10 per difficulty).
'
option explicit
option default integer

const TRUE = 1
const FALSE = 0

const K_UP = 128, K_DOWN = 129, K_LEFT = 130, K_RIGHT = 131
const K_ENTER = 13, K_LF = 10, K_ESC = 27, K_BKSP = 8, K_DEL = 127, K_SPACE = 32

#include "includes/layouts.inc"

const DF_EASY = 0, DF_MEDIUM = 1, DF_HARD = 2
dim string df.name$(2) = ("EASY", "MEDIUM", "HARD")
dim df.style(2) = (F_GREEN, F_GOLD, F_RED)
' Starting sleigh bells, base cruise speed (art px/tick), max wind, chimney catch pad (px),
' hazard spawn %, smoking chimney %, min gap between village objects, town-1 target, max misses
dim df.bells0(2) = (4, 3, 2)
dim float df.spd0(2) = (1.5, 1.9, 2.35)
dim float df.windMax(2) = (0.25, 0.55, 0.85)
dim df.catchPad(2) = (7, 4, 2)
dim df.hazPct(2) = (16, 24, 32)
dim df.smokePct(2) = (12, 20, 28)
dim df.gapMin(2) = (36, 28, 22)
dim df.target0(2) = (6, 8, 10)
dim df.maxMiss(2) = (8, 6, 5)

#include "includes/screen.inc"
#include "includes/font.inc"
#include "includes/ui.inc"
#include "includes/input.inc"
#include "includes/highscore.inc"
#include "includes/dialogs.inc"
#include "includes/game.inc"
#include "includes/intro.inc"

dim menuPick

randomize timer
on key 0
scr.init()
scr.loadAssets()
hs.load()
hs.boot = TRUE
hs.save()
hs.boot = FALSE

do
  menuPick = intro.run()
  if menuPick = MENU_START then
    game.run(menu.diff)
  elseif menuPick = MENU_SCORES then
    dlg.scores(-1, -1)
  elseif menuPick = MENU_EXIT then
    exit do
  end if
loop

scr.restore()
end
