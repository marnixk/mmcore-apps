' game.inc - play loop: aim, volley physics, wall drop, level advance.

const PH_AIM = 0, PH_VOLLEY = 1
const FRAME_MS = 16, IDLE_MS = 4, TICK_MS = 5
const AIM_TAP = 3, AIM_FINE = 1
const AIM_HOLD = 150, AIM_ACCEL = 240
const AIM_RATE = 70, AIM_RATE2 = 110, AIM_FRATE = 24

dim gm.diff, gm.level, gm.score, gm.hits, gm.quit, gm.over, gm.ballsRef
dim gm.landSet, gm.landX
dim gm.phase, gm.aimAng, gm.reserve, gm.spdBase, gm.prismUsed, gm.volleyT
dim gm.drawing, gm.cleared, gm.aimDirty, gm.aimAcc
dim fr.due, gm_tick_now, gm_tick_last, gm_aim_last

' a numbered block on the kill row ends the game; a wedge, prism or pickup there pops
sub gm.checkLose()
  local c, t
  for c = 0 to lay.cols - 1
    t = bd.typ(c, lay.kill_row)
    if t = T_BLOCK and bd.hp(c, lay.kill_row) > 0 then
      gm.over = TRUE
    elseif t <> T_EMPTY and t <> T_BLOCK then
      bd.typ(c, lay.kill_row) = T_EMPTY
      bd.hp(c, lay.kill_row) = 0
      bd.hits(c, lay.kill_row) = 0
      bd.dirty = TRUE
    end if
  next c
end sub

sub gm.drawHud()
  local x, y, n
  x = lay.lx - 20
  y = lay.ly - 20
  scr.copyA(x, y, 70, 21, PG_GAME)
  ui.launcher(lay.lx, lay.ly)
  n = gm.reserve
  if gm.phase = PH_VOLLEY then n = phy.active()
  txt "x" + str$(n), lay.lx + 14, lay.ly - 10, F_GOLD
  scr.markA(x, y, 70, 21)
end sub

' gold floor lip plus the brass band under it. Drawn last so the launcher, the count and balls cannot punch a hole in it.
sub gm.floorRail()
  local w
  w = lay.cols * lay.cell + 2 * lay.th
  scr.copyA(lay.fx, lay.floor_y, w, lay.th + 1, PG_GAME)
  scr.markA(lay.fx, lay.floor_y, w, lay.th + 1)
end sub

' dotted aim: first leg gold, later bounces cyan, ghost ball on the first block
sub gm.drawAim()
  local x, y, vx, vy, n, seg, hit, c, r
  if gm.phase <> PH_AIM then exit sub
  x = lay.lx
  y = lay.ly - 8
  vx = phy.sin256(gm.aimAng)
  vy = -phy.cos256(gm.aimAng)
  seg = 0
  hit = FALSE
  page write PG_BACK
  for n = 1 to 70
    x = x + vx \ 48
    y = y + vy \ 48
    if x <= lay.wx + 1 or x >= lay.wx + lay.cols * lay.cell - 2 then
      vx = -vx
      seg = seg + 1
    end if
    if y <= lay.wy + 1 then
      vy = -vy
      seg = seg + 1
    end if
    if seg > 2 then exit for
    c = (x - lay.wx) \ lay.cell
    r = (y - lay.wy) \ lay.cell
    if r >= 0 and r < lay.rows then c = (x - lay.wx - bd.dx(r)) \ lay.cell
    if bd.inWell(c, r) then
      if bd.typ(c, r) <> T_EMPTY then
        hit = TRUE
        exit for
      end if
    end if
    if n mod 2 = 0 then
      if seg = 0 then
        box x * scr.sc, y * scr.sc, scr.sc + 1, scr.sc + 1, 1, rgb(255, 214, 96), rgb(255, 214, 96)
      else
        box x * scr.sc, y * scr.sc, scr.sc + 1, scr.sc + 1, 1, rgb(120, 220, 255), rgb(120, 220, 255)
      end if
    end if
  next n
  if hit then ui.ball(x, y, 2)
  scr.markA(lay.wx, lay.wy, lay.cols * lay.cell, lay.rows * lay.cell)
end sub

sub gm.redrawScene()
  if bd.dirty then
    bd.redrawAll()
    bd.dirty = FALSE
  end if
  page write PG_BACK
  scr.copyA(0, 0, lay.aw, lay.ah, PG_GAME)
  bd.blitWell()
  gm.drawHud()
  phy.drawAll()
  gm.drawAim()
  gm.floorRail()
  scr.markA(lay.wx - lay.th, lay.wy - lay.th, lay.cols * lay.cell + lay.th * 2, lay.rows * lay.cell + lay.th * 2)
end sub

' aim only: restore the well from the clean page, then the new arc. One flush, so the dots do not flicker.
sub gm.repaintAim()
  gm.drawing = TRUE
  if bd.dirty then bd.redrawAll()
  page write PG_BACK
  bd.blitWell()
  gm.drawHud()
  gm.drawAim()
  gm.floorRail()
  if scr.dirty then scr.flush()
  gm.drawing = FALSE
end sub

' aimAng is degrees off straight up: negative aims left, positive aims right
sub gm.aimNudge(d, n)
  local s, a
  s = n
  if d = 0 or d = 2 then s = -n
  a = gm.aimAng + s
  if a < -78 then a = -78
  if a > 78 then a = 78
  if a = gm.aimAng then exit sub
  gm.aimAng = a
  gm.aimDirty = TRUE
end sub

' from the tick. Each press is one step. A hold past AIM_HOLD streams, and speeds up after AIM_ACCEL.
' Release clears key.held in key.poll, so the stream stops on that tick.
sub gm.aimTick()
  local dt, d, rate, step, now
  now = timer
  dt = now - gm_aim_last
  gm_aim_last = now
  if dt < 1 then exit sub
  if dt > 40 then dt = 40
  do
    if key.qn = 0 then exit do
    d = key.pop()
    if d < 2 then
      gm.aimNudge(d, AIM_FINE)
    else
      gm.aimNudge(d, AIM_TAP)
    end if
  loop
  d = key.held
  if d < 0 then
    gm.aimAcc = 0
    exit sub
  end if
  if now < key.t0 + AIM_HOLD then exit sub
  rate = AIM_FRATE
  if d >= 2 then
    rate = AIM_RATE
    if now >= key.t0 + AIM_HOLD + AIM_ACCEL then rate = AIM_RATE2
  end if
  gm.aimAcc = gm.aimAcc + rate * dt
  step = gm.aimAcc \ 1000
  if step > 4 then step = 4
  gm.aimAcc = gm.aimAcc - step * 1000
  if step > 0 then gm.aimNudge(d, step)
end sub

sub gm.endVolley()
  gm.phase = PH_AIM
  if gm.reserve < 1 then gm.reserve = df.balls0(gm.diff)
  if bd.countBlocks() = 0 then
    gm.cleared = TRUE
    exit sub
  end if
  if gm.landSet then
    lay.lx = gm.landX
    if lay.lx < lay.wx + 6 then lay.lx = lay.wx + 6
    if lay.lx > lay.wx + lay.cols * lay.cell - 6 then lay.lx = lay.wx + lay.cols * lay.cell - 6
  end if
  gm.landSet = FALSE
  if bd.drift >= 0 then bd.dx(bd.drift) = (bd.dx(bd.drift) + 5) mod 12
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
    gm_aim_last = timer
    gm.aimAcc = 0
    fr.due = timer
    on key key.onKey
    settick TICK_MS, gm.tick
  else
    settick 0, gm.tick
    on key 0
  end if
end sub

sub gm.tick()
  local dt, n
  key.poll()
  if gm.drawing then exit sub
  if key.pause then exit sub
  if gm.phase = PH_AIM then
    gm.aimTick()
    exit sub
  end if
  if gm.phase <> PH_VOLLEY then
    gm_tick_last = timer
    exit sub
  end if
  n = 0
  do
    dt = timer - gm_tick_last
    if dt < 1 then exit do
    if dt > 32 then dt = 32
    gm_tick_last = gm_tick_last + dt
    phy.step(dt)
    if phy.active() = 0 then
      gm.endFlag = TRUE
      exit do
    end if
    n = n + 1
  loop until n >= 22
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
    key.onKey()
    if key.pause then
      key.pause = FALSE
      gm.pauseGame()
      if gm.quit then exit do
    end if
    if gm.phase = PH_AIM then
      if key.fire then
        key.fire = FALSE
        phy.fireSwarm()
        gm.redrawScene()
        scr.present()
        gm.aimDirty = FALSE
      elseif gm.aimDirty then
        gm.aimDirty = FALSE
        gm.repaintAim()
      end if
    end if
    if gm.endFlag then
      gm.endFlag = FALSE
      gm.endVolley()
      if gm.cleared or gm.over then exit do
    end if
    if timer >= fr.due then
      if gm.phase <> PH_AIM then
        gm.drawing = TRUE
        gm.redrawScene()
        gm.drawing = FALSE
        if scr.dirty then scr.flush()
      end if
      fr.due = timer + FRAME_MS
    end if
    pause max(1, min(IDLE_MS, fr.due - timer))
  loop
  gm.handlers(FALSE)
end sub

sub gm.setupLevel()
  gm.reserve = df.balls0(gm.diff)
  gm.ballsRef = gm.reserve
  bd.fillLevel(gm.level, gm.diff)
  bd.redrawAll()
  page copy PG_WELL to PG_BACK
  page write PG_BACK
  scr.copyA(0, 0, lay.aw, lay.ah, PG_GAME)
  bd.blitWell()
  gm.phase = PH_AIM
  gm.aimAng = 62
  gm.spdBase = df.spd0(gm.diff)
  gm.prismUsed = FALSE
  gm.volleyT = 0
  phy.clear()
  gm.aimDirty = FALSE
  gm.aimAcc = 0
  gm_aim_last = timer
  gm.drawHud()
  gm.drawAim()
  gm.floorRail()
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