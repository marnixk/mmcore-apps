' physics.inc - float balls, swept sub-steps, timed volley, wedges and prisms.
'
' Positions are art pixels and velocities art px per ms, all FLOAT (the game runs
' under option default integer, so every float here is declared as one). The
' only rounding is CINT when a ball is plotted.
'
' Each ball moves in sub-steps of at most STEP_MAX px (half the ball radius), x
' then y. A sub-step that would make the ball's box overlap a numbered block is
' undone and that velocity component flips, so a ball can never tunnel and each
' contact is exactly one hit. Walls and the ceiling mirror the overshoot.

const BALL_MAX = 64
const BALL_CAP = 50
const BALL_R = 3.5
const STEP_MAX = 1.75
const FIRE_GAP = 107
const FLIP_PCT = 3
const VOLLEY_MS = 19000
const SPEEDUP = 1.06
const WEDGE_COOL = 90
const PRISM_DEG = 25
const MIN_VY = 0.2
const GHOST = BALL_MAX

' slot GHOST is the dry-run ball the aim arc traces with
dim bal.on(BALL_MAX)
dim float bal.x(BALL_MAX), bal.y(BALL_MAX), bal.vx(BALL_MAX), bal.vy(BALL_MAX)
dim float bal.sp(BALL_MAX), bal.wt(BALL_MAX), bal.t0(BALL_MAX)
dim float bal.fx(BALL_MAX), bal.fy(BALL_MAX)
dim bal.wc(BALL_MAX), bal.wr(BALL_MAX), bal.fe(BALL_MAX)
dim bal.n = 0

' volley state: sim clock (ms of simulated time), timed launches
dim float gm.simT, gm.nextFire, gm.fireAng, gm.fireSpd
dim gm.toFire, gm.fired, gm.landed

' test counters (cheap, always on)
dim phy.hitN, phy.wallN

' event codes for bal.fe (first thing a ball touched) and phy_stop (arc)
const EV_NONE = 0, EV_LEFT = 1, EV_RIGHT = 2, EV_TOP = 3, EV_BLOCK = 4, EV_SPECIAL = 5

dim float phy_wl, phy_wr, phy_wt, phy_land, phy_sx, phy_sy, phy_low, phy_x, phy_y
dim integer phy_c, phy_r, phy_stop, phy_dry, phy_k, phy_n
dim float phy_bx, phy_by, phy_m, phy_ov, phy_best
' scratch for phy.solidAt: globals, because LOCAL costs time on every call and
' this runs twice per sub-step near the blocks (nothing it calls uses them)
dim integer so_r, so_r0, so_r1, so_c, so_c0, so_c1
dim float so_cx, so_cy, so_ox, so_oy
' same for the per-ball, per-tick paths (phy.advance, phy.special, phy.hit)
dim integer ad_k, ad_n, sp_t, hit_flip
dim float ad_h

' unit aim vector. ang stays float; the only rounding is the caller's CINT into pixels.
function phy.aimSin(f_ang as float) as float
  phy.aimSin = sin(f_ang * 3.14159265 / 180)
end function

function phy.aimCos(f_ang as float) as float
  phy.aimCos = cos(f_ang * 3.14159265 / 180)
end function

' well bounds for the ball centre, and the launch point (also the arc start)
sub phy.bounds()
  phy_wl = lay.wx + BALL_R
  phy_wr = lay.wx + lay.cols * lay.cell - BALL_R
  phy_wt = lay.wy + BALL_R
  phy_sx = lay.lx
  phy_sy = lay.ly - 8
  phy_land = phy_sy
  phy.lowMark()
end sub

' phy_low: bottom edge of the lowest row holding anything. Below it a ball only
' needs the wall checks, which is where it spends most of its flight. Rows only
' empty out during a volley, so the mark set at launch stays safe.
sub phy.lowMark()
  local r, c
  phy_low = lay.wy
  for r = lay.rows - 1 to 0 step -1
    for c = 0 to lay.cols - 1
      if bd.typ(c, r) <> T_EMPTY then
        phy_low = lay.wy + (r + 1) * lay.cell
        exit sub
      end if
    next c
  next r
end sub

sub phy.clear()
  local i
  for i = 0 to BALL_MAX
    bal.on(i) = FALSE
    bal.wc(i) = -1
    bal.wr(i) = -1
  next i
  bal.n = 0
  gm.toFire = 0
  gm.fired = 0
  gm.landed = 0
  phy.bounds()
end sub

function phy.slot()
  local i
  for i = 0 to BALL_MAX - 1
    if not bal.on(i) then
      phy.slot = i
      exit function
    end if
  next i
  phy.slot = -1
end function

' spd is art px per second
sub phy.spawn(i, f_ang as float, f_spd as float)
  bal.on(i) = TRUE
  bal.x(i) = phy_sx
  bal.y(i) = phy_sy
  bal.sp(i) = f_spd / 1000.0
  bal.vx(i) = phy.aimSin(f_ang) * bal.sp(i)
  bal.vy(i) = -phy.aimCos(f_ang) * bal.sp(i)
  bal.t0(i) = gm.simT
  bal.wc(i) = -1
  bal.wr(i) = -1
  bal.fe(i) = EV_NONE
  if i < GHOST then bal.n = bal.n + 1
end sub

function phy.active()
  phy.active = bal.n
end function

sub phy.kill(i)
  if not bal.on(i) then exit sub
  bal.on(i) = FALSE
  bal.n = bal.n - 1
  if bal.n < 0 then bal.n = 0
end sub

dim spk.x(3), spk.y(3), spk.f(3), spk.t(3), spk.n

sub phy.spark(px, py, flip)
  local i
  i = spk.n mod 4
  spk.x(i) = px
  spk.y(i) = py
  spk.f(i) = 0
  if flip then spk.f(i) = 1
  spk.t(i) = 10
  spk.n = i + 1
end sub

' first event of a ball, for the arc comparison in the smoke test
sub phy.event(i, e)
  if bal.fe(i) <> EV_NONE then exit sub
  bal.fe(i) = e
  bal.fx(i) = bal.x(i)
  bal.fy(i) = bal.y(i)
end sub

' numbered block overlapping the ball box at (x, y)? Picks the cell with the most
' overlap so a seam between two blocks counts as one hit. Sets phy_c, phy_r.
function phy.solidAt(f_so_x as float, f_so_y as float)
  local so_r, so_r0, so_r1, so_c, so_c0, so_c1
  local float f_so_cx, f_so_cy, f_so_ox, f_so_oy
  phy.solidAt = FALSE
  phy_best = 0
  so_r0 = int((f_so_y - BALL_R - lay.wy) / lay.cell)
  so_r1 = int((f_so_y + BALL_R - lay.wy) / lay.cell)
  if so_r0 < 0 then so_r0 = 0
  if so_r1 > lay.rows - 1 then so_r1 = lay.rows - 1
  for so_r = so_r0 to so_r1
    so_c0 = int((f_so_x - BALL_R - lay.wx - bd.dx(so_r)) / lay.cell)
    so_c1 = int((f_so_x + BALL_R - lay.wx - bd.dx(so_r)) / lay.cell)
    if so_c0 < 0 then so_c0 = 0
    if so_c1 > lay.cols - 1 then so_c1 = lay.cols - 1
    for so_c = so_c0 to so_c1
      if bd.typ(so_c, so_r) = T_BLOCK then
        if bd.hp(so_c, so_r) > 0 then
          f_so_cx = lay.wx + so_c * lay.cell + bd.dx(so_r)
          f_so_cy = lay.wy + so_r * lay.cell
          f_so_ox = min(f_so_x + BALL_R, f_so_cx + lay.cell) - max(f_so_x - BALL_R, f_so_cx)
          f_so_oy = min(f_so_y + BALL_R, f_so_cy + lay.cell) - max(f_so_y - BALL_R, f_so_cy)
          if f_so_ox > 0 and f_so_oy > 0 and f_so_ox * f_so_oy > phy_best then
            phy_best = f_so_ox * f_so_oy
            phy_c = so_c
            phy_r = so_r
            phy.solidAt = TRUE
          end if
        end if
      end if
    next so_c
  next so_r
end function

' one hit on the block phy_c, phy_r: exactly one HP, redraw, spark, 3% surprise flip.
' The flip sends the ball straight back along its incoming path (never into the block).
sub phy.hit(i, axis)
  hit_flip = FALSE
  if int(rnd * 100) < FLIP_PCT then
    hit_flip = TRUE
    if axis = 0 then
      bal.vy(i) = -bal.vy(i)
    else
      bal.vx(i) = -bal.vx(i)
    end if
  end if
  phy.spark(cint(bal.x(i)), cint(bal.y(i)), hit_flip)
  bd.hitBlock(phy_c, phy_r)
  phy.hitN = phy.hitN + 1
  gm.hits = gm.hits + 1
  gm.score = gm.score + 1
end sub

' keep a ball from going nearly flat after a split (no endless wall-to-wall run)
sub phy.fixAngle(i)
  local float f_sp, f_ay
  f_sp = bal.sp(i)
  f_ay = f_sp * MIN_VY
  if abs(bal.vy(i)) >= f_ay then exit sub
  if bal.vy(i) < 0 then
    bal.vy(i) = -f_ay
  else
    bal.vy(i) = f_ay
  end if
  if bal.vx(i) < 0 then
    bal.vx(i) = -sqr(f_sp * f_sp - f_ay * f_ay)
  else
    bal.vx(i) = sqr(f_sp * f_sp - f_ay * f_ay)
  end if
end sub

sub phy.rotate(i, f_dg as float)
  local float f_s, f_c, f_vx
  f_s = sin(f_dg * 3.14159265 / 180)
  f_c = cos(f_dg * 3.14159265 / 180)
  f_vx = bal.vx(i)
  bal.vx(i) = f_vx * f_c - bal.vy(i) * f_s
  bal.vy(i) = f_vx * f_s + bal.vy(i) * f_c
end sub

' the first prism hit in a volley splits the ball into two, PRISM_DEG either side
' of its path at the same speed. Every prism shatters on contact.
sub phy.splitPrism(i)
  local j
  if gm.prismUsed then exit sub
  gm.prismUsed = TRUE
  j = phy.slot()
  if j < 0 then exit sub
  bal.on(j) = TRUE
  bal.x(j) = bal.x(i)
  bal.y(j) = bal.y(i)
  bal.vx(j) = bal.vx(i)
  bal.vy(j) = bal.vy(i)
  bal.sp(j) = bal.sp(i)
  bal.t0(j) = gm.simT
  bal.wc(j) = -1
  bal.wr(j) = -1
  bal.fe(j) = EV_SPECIAL
  bal.fx(j) = bal.x(i)
  bal.fy(j) = bal.y(i)
  bal.n = bal.n + 1
  phy.rotate(i, PRISM_DEG)
  phy.rotate(j, -PRISM_DEG)
  phy.fixAngle(i)
  phy.fixAngle(j)
end sub

' is the ball touching the solid half of wedge c, r? (sheet order TL, TR, BL, BR)
function phy.inWedge(i, c, r)
  local d
  local float f_k
  phy_bx = bal.x(i) - (lay.wx + c * lay.cell + bd.dx(r))
  phy_by = bal.y(i) - (lay.wy + r * lay.cell)
  phy_m = lay.cell
  f_k = BALL_R
  d = bd.dir(c, r)
  if d = 0 then
    phy.inWedge = (phy_bx + phy_by <= phy_m + f_k)
  elseif d = 1 then
    phy.inWedge = (phy_by <= phy_bx + f_k)
  elseif d = 2 then
    phy.inWedge = (phy_by >= phy_bx - f_k)
  else
    phy.inWedge = (phy_bx + phy_by >= phy_m - f_k)
  end if
end function

' the hypotenuse throws the ball away from the solid corner at 45 degrees, same speed,
' then the centre is pushed clear of the wedge so the next step cannot re-hit it.
sub phy.wedge(i, c, r)
  local d, j
  local float f_s, f_px, f_py
  if bal.wc(i) = c and bal.wr(i) = r then
    if gm.simT - bal.wt(i) < WEDGE_COOL then exit sub
  end if
  if not phy.inWedge(i, c, r) then exit sub
  if phy_dry then
    phy_stop = EV_SPECIAL
    exit sub
  end if
  phy.event(i, EV_SPECIAL)
  d = bd.dir(c, r)
  f_s = bal.sp(i) * 0.70710678
  if d = 0 or d = 2 then bal.vx(i) = f_s else bal.vx(i) = -f_s
  if d = 0 or d = 1 then bal.vy(i) = f_s else bal.vy(i) = -f_s
  f_px = bal.x(i)
  f_py = bal.y(i)
  for j = 1 to lay.cell + 6
    if not phy.inWedge(i, c, r) then exit for
    bal.x(i) = bal.x(i) + sgn(bal.vx(i))
    bal.y(i) = bal.y(i) + sgn(bal.vy(i))
  next j
  bal.x(i) = bal.x(i) + sgn(bal.vx(i))
  bal.y(i) = bal.y(i) + sgn(bal.vy(i))
  if bal.x(i) < phy_wl then bal.x(i) = phy_wl
  if bal.x(i) > phy_wr then bal.x(i) = phy_wr
  if bal.y(i) < phy_wt then bal.y(i) = phy_wt
  ' never push into a numbered block: stay at the contact point, the 90 ms ignore covers it
  if phy.solidAt(bal.x(i), bal.y(i)) then
    bal.x(i) = f_px
    bal.y(i) = f_py
  end if
  bal.wc(i) = c
  bal.wr(i) = r
  bal.wt(i) = gm.simT
  bd.wedgeHit(c, r)
end sub

' wedge, prism or ring under the ball centre
sub phy.special(i)
  phy_r = int((bal.y(i) - lay.wy) / lay.cell)
  if phy_r < 0 or phy_r >= lay.rows then exit sub
  phy_c = int((bal.x(i) - lay.wx - bd.dx(phy_r)) / lay.cell)
  if phy_c < 0 or phy_c >= lay.cols then exit sub
  sp_t = bd.typ(phy_c, phy_r)
  if sp_t = T_EMPTY or sp_t = T_BLOCK then exit sub
  if sp_t = T_WEDGE then
    phy.wedge(i, phy_c, phy_r)
    exit sub
  end if
  if phy_dry then
    phy_stop = EV_SPECIAL
    exit sub
  end if
  phy.event(i, EV_SPECIAL)
  if sp_t = T_PRISM then phy.splitPrism(i)
  if sp_t = T_PLUS then
    if gm.reserve < BALL_CAP then gm.reserve = gm.reserve + 1
  end if
  bd.typ(phy_c, phy_r) = T_EMPTY
  bd.hp(phy_c, phy_r) = 0
  bd.dirty = TRUE
end sub

' one swept sub-step of h ms: x then y. phy_dry traces without touching the board
' and stops (phy_stop) at the first block or special, for the aim arc.
sub phy.sub(i, f_h as float)
  phy_x = bal.x(i) + bal.vx(i) * f_h
  if phy_x < phy_wl then
    phy_x = phy_wl + phy_wl - phy_x
    bal.vx(i) = abs(bal.vx(i))
    phy.event(i, EV_LEFT)
    phy.wallN = phy.wallN + 1
  elseif phy_x > phy_wr then
    phy_x = phy_wr + phy_wr - phy_x
    bal.vx(i) = -abs(bal.vx(i))
    phy.event(i, EV_RIGHT)
    phy.wallN = phy.wallN + 1
  end if
  phy_y = bal.y(i) + bal.vy(i) * f_h
  if phy_y < phy_wt then
    phy_y = phy_wt + phy_wt - phy_y
    bal.vy(i) = abs(bal.vy(i))
    phy.event(i, EV_TOP)
    phy.wallN = phy.wallN + 1
  end if
  ' open floor area under every block: walls only
  if phy_y - BALL_R >= phy_low and bal.y(i) - BALL_R >= phy_low then
    bal.x(i) = phy_x
    bal.y(i) = phy_y
    exit sub
  end if
  if phy.solidAt(phy_x, bal.y(i)) then
    if phy_dry then
      phy_stop = EV_BLOCK
      exit sub
    end if
    phy.event(i, EV_BLOCK)
    bal.vx(i) = -bal.vx(i)
    phy.hit(i, 0)
  else
    bal.x(i) = phy_x
  end if
  if phy.solidAt(bal.x(i), phy_y) then
    if phy_dry then
      phy_stop = EV_BLOCK
      exit sub
    end if
    phy.event(i, EV_BLOCK)
    bal.vy(i) = -bal.vy(i)
    phy.hit(i, 1)
  else
    bal.y(i) = phy_y
  end if
  phy.special(i)
end sub

' advance one ball dt ms in sub-steps no longer than STEP_MAX px; land on the floor
sub phy.advance(i, f_dt as float)
  if f_dt <= 0 then exit sub
  ad_n = int(bal.sp(i) * f_dt / STEP_MAX) + 1
  ad_h = f_dt / ad_n
  for ad_k = 1 to ad_n
    phy.sub(i, ad_h)
    if bal.vy(i) > 0 and bal.y(i) >= phy_land then
      if not gm.landSet then
        gm.landSet = TRUE
        gm.landX = cint(bal.x(i))
      end if
      gm.landed = gm.landed + 1
      phy.kill(i)
      exit sub
    end if
  next ad_k
end sub

' dt ms of simulated time: move the balls in flight, then launch any that are due
' this step and move each by the part of the step after its launch time, so the
' swarm stays evenly spaced on the aimed line whatever the tick length.
sub phy.step(f_dt as float)
  local i
  local float f_t
  if gm.simT - gm.volleyT > VOLLEY_MS then
    for i = 0 to BALL_MAX - 1
      if bal.on(i) then
        bal.vx(i) = bal.vx(i) * SPEEDUP
        bal.vy(i) = bal.vy(i) * SPEEDUP
        bal.sp(i) = bal.sp(i) * SPEEDUP
      end if
    next i
    gm.fireSpd = gm.fireSpd * SPEEDUP
    gm.volleyT = gm.simT
  end if
  phy_dry = FALSE
  for i = 0 to BALL_MAX - 1
    if bal.on(i) then phy.advance(i, f_dt)
  next i
  f_t = gm.simT + f_dt
  do while gm.toFire > 0
    if gm.nextFire > f_t then exit do
    i = phy.slot()
    if i < 0 then exit do
    gm.simT = gm.nextFire
    phy.spawn(i, gm.fireAng, gm.fireSpd)
    gm.toFire = gm.toFire - 1
    gm.fired = gm.fired + 1
    gm.nextFire = gm.nextFire + FIRE_GAP
    phy.advance(i, f_t - gm.simT)
  loop
  gm.simT = f_t
end sub

sub phy.drawBall(i)
  local px, py
  px = cint(bal.x(i))
  py = cint(bal.y(i))
  ui.ball(px, py, (timer \ 80 + i) mod 3)
  scr.markA(px - BALL_SZ, py - BALL_SZ, BALL_SZ * 2 + 2, BALL_SZ * 2 + 2)
end sub

sub phy.drawAll()
  local i
  for i = 0 to BALL_MAX - 1
    if bal.on(i) then phy.drawBall(i)
  next i
  for i = 0 to 3
    if spk.t(i) > 0 then
      ui.spr(SH_SPARK_X + spk.f(i) * 16, SH_SPARK_Y, 14, 14, spk.x(i) - 6, spk.y(i) - 6)
      scr.markA(spk.x(i) - 8, spk.y(i) - 8, 16, 16)
      spk.t(i) = spk.t(i) - 1
    end if
  next i
end sub

' arm the volley: the whole swarm leaves on gm.aimAng, one ball every FIRE_GAP ms.
' The swarm size (gm.reserve) carries over; rings grow it.
sub phy.fireSwarm()
  phy.clear()
  gm.prismUsed = FALSE
  if gm.reserve < 1 then gm.reserve = 1
  gm.toFire = gm.reserve
  gm.ballsRef = gm.reserve
  gm.fireAng = gm.aimAng
  gm.fireSpd = gm.spdBase / 2.0
  gm.simT = 0
  gm.nextFire = 0
  gm.volleyT = 0
  gm.landSet = FALSE
  gm.phase = PH_VOLLEY
end sub
