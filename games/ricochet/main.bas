'
'   RICOCHET - mmcore edition
'
'   Breakout-style ricochet: aim and fire a swarm of balls through a 9x15 well,
'   wear down HP blocks, use wedges and prisms, grab extra balls. Walls drop
'   after each volley. Completely silent (plays nicely with JUKE).
'
'   Run from its own folder:  RUN "main.bas"
'   High scores live in C:/.ricochet (top 10 per difficulty).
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
' balls in the launcher at level start, base speed (art px/s at FP scale), HP scale %
dim df.balls0(2) = (4, 3, 2)   ' 1.0.7: starting balls per difficulty (Easy/Medium/Hard)
dim df.spd0(2) = (390, 450, 510)
dim df.hpPct(2) = (75, 100, 130)
' difficulty hint lines (menu)
dim string df.hint1$(2) = ("MORE PRISMS, SOFTER WALL", "HP GROWS WITH YOUR SWARM", "FEWER PRISMS, HOT WALL")
dim string df.hint2$(2) = ("", "", "")

#include "includes/screen.inc"
#include "includes/font.inc"
#include "includes/ui.inc"
#include "includes/input.inc"
#include "includes/music.inc"
#include "includes/well.inc"
#include "includes/physics.inc"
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
hsBootDone:
on error
hs.boot = FALSE
music.start()

mainMenu:
on error
do
  menuPick = intro.run()
  if menuPick = MENU_START then
    game.run(menu.diff)
  elseif menuPick = MENU_SCORES then
    dlg.scores(-1, -1)
  end if
loop until menuPick = MENU_QUIT

music.stop()
scr.restore()
end

hsSaveFail:
hs.ok = FALSE
if hs.boot then resume hsBootDone
resume mainMenu