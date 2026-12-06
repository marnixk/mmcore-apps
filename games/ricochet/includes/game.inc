' game.inc - play loop: aim, volley physics, wall drop, level advance.

const PH_AIM = 0, PH_VOLLEY = 1
const FRAME_MS = 16, IDLE_MS = 4, TICK_MS = 5
const AIM_TAP = 1, AIM_FINE = 0.25
const AIM_HOLD = 150, AIM_ACCEL = 240
const AIM_RATE = 40, AIM_RATE2 = 110, AIM_FRATE = 15

dim gm.diff, gm.level, gm.score, gm.hits, gm.quit, gm.over, gm.ballsRef
dim gm.landSet, gm.landX
dim gm.phase, gm.reserve, gm.spdBase, gm.prismUsed, gm.volleyT
dim gm.drawing, gm.cleared, gm.aimDirty, gm.aimDir
dim float gm.aimAng, gm.aimHeld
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

' dotted aim: first leg gold, later bounces cyan, ghost ball on the first block.
' x,y stay float; cint only when a pixel is plotted.
sub gm.drawAim()
  local float x, y, vx, vy
  local n, seg, hit, c, r, px, py
  if gm.phase <> PH_AIM then exit sub
  x = lay.lx
  y = lay.ly - 8
  vx = phy.aimSin(gm.aimAng)
  vy = -phy.aimCos(gm.aimAng)
  seg = 0
  hit = FALSE
  px = cint(x)
  py = cint(y)
  page write PG_BACK
  for n = 1 to 80
    x = x + vx * 2.5
    y = y + vy * 2.5
    if x <= lay.wx + 1 or x >= lay.wx + lay.cols * lay.cell - 2 then
      vx = -vx
      seg = seg + 1
    end if
    if y <= lay.wy + 1 then
      vy = -vy
      seg = seg + 1
    end if
    if seg > 2 then exit for
    px = cint(x)
    py = cint(y)
    c = (px - lay.wx) \ lay.cell
    r = (py - lay.wy) \ lay.cell
    if r >= 0 and r < lay.rows then c = (px - lay.wx - bd.dx(r)) \ lay.cell
    if bd.inWell(c, r) then
      if bd.typ(c, r) <> T_EMPTY then
        hit = TRUE
        exit for
      end if
    end if
    if n mod 2 = 0 then
      if seg = 0 then
        box px * scr.sc, py * scr.sc, scr.sc + 1, scr.sc + 1, 1, rgb(255, 214, 96), rgb(255, 214, 96)
      else
        box px * scr.sc, py * scr.sc, scr.sc + 1, scr.sc + 1, 1, rgb(120, 220, 255), rgb(120, 220, 255)
      end if
    end if
  next n
  if hit then ui.ball(px, py, 2)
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

' aimAng is degrees off straight up: negative aims left, positive aims right.
' n must be float: an integer parameter truncates 0.25 to 0.
sub gm.aimAdd(d, n as float)
  local float s, a
  s = n
  if d = 0 or d = 2 then s = -n
  a = gm.aimAng + s
  if a < -78 then a = -78
  if a > 78 then a = 78
  if a = gm.aimAng then exit sub
  gm.aimAng = a
  gm.aimDirty = TRUE
end sub

' degrees since the press: none until AIM_HOLD, then AIM_RATE, then AIM_RATE2.
' Up/Down stay on the slow rate. This is the integral, not a per-tick integer step.
function gm.aimTravel(d, elapsed as float) as float
  local float t, head
  if elapsed <= AIM_HOLD then
    gm.aimTravel = 0
    exit function
  end if
  t = elapsed - AIM_HOLD
  if d < 2 then
    gm.aimTravel = t * AIM_FRATE / 1000.0
    exit function
  end if
  if t <= AIM_ACCEL then
    gm.aimTravel = t * AIM_RATE / 1000.0
    exit function
  end if
  head = AIM_ACCEL * AIM_RATE / 1000.0
  gm.aimTravel = head + (t - AIM_ACCEL) * AIM_RATE2 / 1000.0
end function

sub gm.aimStream(d, elapsed as float)
  local float target, delta
  if d <> gm.aimDir then
    gm.aimDir = d
    gm.aimHeld = 0
  end if
  target = gm.aimTravel(d, elapsed)
  delta = target - gm.aimHeld
  gm.aimHeld = target
  if delta <> 0 then gm.aimAdd(d, delta)
end sub

' from the tick. A press is one step. A hold adds the rate times real elapsed seconds.
' Release clears key.held in key.poll, so the stream stops on that tick.
sub gm.aimTick()
  local float elapsed
  local d, now
  now = timer
  do
    if key.qn = 0 then exit do
    d = key.pop()
    if d < 2 then
      gm.aimAdd(d, AIM_FINE)
    else
      gm.aimAdd(d, AIM_TAP)
    end if
  loop
  if now <= gm_aim_last then
    gm_aim_last = now
    exit sub
  end if
  gm_aim_last = now
  d = key.held
  if d < 0 then
    gm.aimDir = -1
    gm.aimHeld = 0
    exit sub
  end if
  elapsed = now - key.t0
  gm.aimStream(d, elapsed)
end sub

' smoke hook only. Ten left taps, then a one-second right hold sampled every
' TICK_MS. Elapsed is timer - key.t0, the same difference the tick uses.
' PAUSE would spin the harness one command per poll and jump the clock.
sub gm.aimProbe()
  local float saved, tap, held, prev, s, c, bx, by, bl, ux, uy, ex, ey, err
  local i, saw
  open "C:/aimlog.txt" for output as #1
  saved = gm.aimAng
  gm.aimAng = 62
  gm.aimHeld = 0
  gm.aimDir = -1
  gm_aim_last = timer - 1
  for i = 1 to 10
    key.press(2)
    gm.aimTick()
  next i
  key.held = -1
  key.qn = 0
  key.ah(2) = FALSE
  tap = gm.aimAng
  print #1, "AIM TAP "; tap
  if abs(tap - 52) > 0.0001 then print "?AIM TAP FAIL "; tap
  gm.aimAng = 0
  gm.aimHeld = 0
  gm.aimDir = -1
  key.held = 3
  prev = 0
  saw = FALSE
  for i = 0 to 200
    key.held = 3 : key.t0 = timer - i * TICK_MS : gm_aim_last = timer - 1 : gm.aimTick()
    if gm.aimAng < prev - 2 then print "?AIM HOLD FAIL "; gm.aimAng
    if abs(gm.aimAng - cint(gm.aimAng)) > 0.01 then saw = TRUE
    prev = gm.aimAng : print #1, "AIM HOLD "; gm.aimAng
  next i
  held = gm.aimAng
  print #1, "AIM HOLD END "; held
  if saw = FALSE then print "?AIM HOLD COARSE"
  if abs(held - 76.7) > 0.6 then print "?AIM HOLD RANGE "; held
  gm.aimAng = 62.25
  if abs(gm.aimAng - 62.25) > 0.000001 then print "?AIM STORE FAIL "; gm.aimAng
  s = phy.aimSin(gm.aimAng)
  c = phy.aimCos(gm.aimAng)
  phy.clear()
  phy.spawn(0, gm.aimAng, gm.spdBase)
  bx = bal.vx(0) / 256.0
  by = bal.vy(0) / 256.0
  bl = sqr(bx * bx + by * by)
  ux = bx / bl
  uy = by / bl
  ex = (s - ux) * 100
  ey = (-c - uy) * 100
  err = sqr(ex * ex + ey * ey)
  print #1, "AIM ARC "; err
  if err > 0.05 then print "?AIM ARC FAIL "; err
  close #1
  phy.clear()
  key.held = -1
  key.ah(3) = FALSE
  key.qn = 0
  gm.aimAng = saved
  gm.aimHeld = 0
  gm.aimDir = -1
  gm.aimDirty = FALSE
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
    gm.aimHeld = 0
    gm.aimDir = -1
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
  gm.aimHeld = 0
  gm.aimDir = -1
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