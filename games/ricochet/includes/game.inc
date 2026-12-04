' game.inc - play loop: aim, volley physics, wall drop, level advance.

const PH_AIM = 0, PH_VOLLEY = 1
const FRAME_MS = 16, IDLE_MS = 4, TICK_MS = 5
const AIM_STEP = 4

dim gm.diff, gm.level, gm.score, gm.hits, gm.quit, gm.over, gm.ballsRef
dim gm.phase, gm.aimAng, gm.reserve, gm.spdBase, gm.prismUsed, gm.volleyT
dim gm.drawing, gm.cleared
dim fr.due, gm_tick_now, gm_tick_last

sub gm.checkLose()
  local c, r
  for r = lay.kill_row - 1 to lay.rows - 1
    for c = 0 to lay.cols - 1
      if bd.typ(c, r) <> T_EMPTY then
        gm.over = TRUE
        exit sub
      end if
    next c
  next r
end sub

sub gm.drawHud()
  local s = scr.sc, x, y, w, h, t$
  if gm.phase = PH_AIM then
    x = lay.lx - 30
    y = lay.ly - 6
    w = 60
    h = 20
    scr.copyA(x, y, w, h, PG_GAME)
    t$ = "x" + str$(gm.reserve)
    txtC t$, lay.lx, lay.ly - 2, F_GOLD
    scr.markA(x, y, w, h)
  end if
end sub

sub gm.drawAim()
  local x0, y0, x1, y1, a
  if gm.phase <> PH_AIM then exit sub
  x0 = lay.lx
  y0 = lay.ly
  a = gm.aimAng
  x1 = x0 + (phy.sin256(a) * 24) \ 256
  y1 = y0 - (phy.cos256(a) * 24) \ 256
  page write PG_BACK
  line x0 * scr.sc, y0 * scr.sc, x1 * scr.sc, y1 * scr.sc, rgb(255, 220, 80)
  scr.markA(x0 - 30, y0 - 30, 60, 60)
end sub

sub gm.redrawScene()
  if bd.dirty then
    bd.redrawAll()
    bd.dirty = FALSE
  end if
  page write PG_BACK
  scr.copyA(0, 0, lay.aw, lay.ah, PG_GAME)
  bd.blitWell()
  phy.drawAll()
  gm.drawHud()
  gm.drawAim()
end sub

sub gm.aimKey(d)
  if d = 2 then gm.aimAng = max(12, gm.aimAng - AIM_STEP)
  if d = 3 then gm.aimAng = min(168, gm.aimAng + AIM_STEP)
end sub

sub gm.endVolley()
  gm.phase = PH_AIM
  if gm.reserve < 1 then gm.reserve = df.balls0(gm.diff)
  if bd.countBlocks() = 0 then
    gm.cleared = TRUE
    exit sub
  end if
  bd.dropRows()
  bd.spawnTopRow(gm.level, gm.diff)
  gm.level = gm.level + 1
  bd.lvl = gm.level
  bd.redrawAll()
  gm.checkLose()
  gm.redrawScene()
  scr.present()
end sub

sub gm.handlers(on)
  if on then
    key.reset()
    gm_tick_last = timer
    fr.due = timer
    on key key.onKey
    settick TICK_MS, gm.tick
  else
    settick 0, gm.tick
    on key 0
  end if
end sub

sub gm.tick()
  local dt
  key.poll()
  if gm.drawing then exit sub
  if key.pause then exit sub
  gm_tick_now = timer
  dt = gm_tick_now - gm_tick_last
  if dt < 1 then exit sub
  gm_tick_last = gm_tick_now
  if gm.phase = PH_VOLLEY then
    phy.step(dt)
    if phy.active() = 0 then gm.endFlag = TRUE
  end if
end sub

dim gm.endFlag = FALSE

sub gm.pauseGame()
  gm.handlers(FALSE)
  gm.quit = dlg.pause()
  if gm.quit then exit sub
  gm.redrawScene()
  scr.present()
  gm.handlers(TRUE)
end sub

sub gm.play()
  local pk
  gm.handlers(TRUE)
  gm.endFlag = FALSE
  do
    if key.pause then
      key.pause = FALSE
      gm.pauseGame()
      if gm.quit then exit do
    end if
    if gm.phase = PH_AIM then
      pk = key.pop()
      if pk >= 0 then gm.aimKey(pk)
      if key.fire then
        key.fire = FALSE
        phy.fireSwarm()
        gm.redrawScene()
        scr.present()
      end if
    end if
    if gm.endFlag then
      gm.endFlag = FALSE
      gm.endVolley()
      if gm.cleared or gm.over then exit do
    end if
    if timer >= fr.due then
      gm.drawing = TRUE
      gm.redrawScene()
      gm.drawing = FALSE
      if scr.dirty then scr.flush()
      fr.due = timer + FRAME_MS
    end if
    pause max(1, min(IDLE_MS, fr.due - timer))
  loop
  gm.handlers(FALSE)
end sub

sub gm.setupLevel()
  bd.fillLevel(gm.level, gm.diff)
  bd.redrawAll()
  page copy PG_WELL to PG_BACK
  page write PG_BACK
  scr.copyA(0, 0, lay.aw, lay.ah, PG_GAME)
  bd.blitWell()
  gm.phase = PH_AIM
  gm.aimAng = 90
  gm.reserve = df.balls0(gm.diff)
  gm.ballsRef = gm.reserve
  gm.spdBase = df.spd0(gm.diff)
  gm.prismUsed = FALSE
  gm.volleyT = 0
  phy.clear()
  gm.drawHud()
  scr.present()
end sub

sub game.run(diff)
  gm.diff = diff
  gm.level = 1
  gm.score = 0
  gm.hits = 0
  gm.quit = FALSE
  gm.over = FALSE
  scr.useDim()
  page write PG_GAME
  load png "gfx/game_" + lay.res$ + ".png", 0, 0
  gm.setupLevel()
  do
    gm.cleared = FALSE
    gm.play()
    if gm.quit or gm.over then exit do
    if gm.cleared then
      dlg.levelUp()
      if gm.quit then exit do
      gm.level = gm.level + 1
      gm.setupLevel()
    end if
  loop
  gm.handlers(FALSE)
  if gm.over then dlg.gameOver()
end sub