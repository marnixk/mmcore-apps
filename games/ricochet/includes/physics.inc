' physics.inc - sub-pixel balls (FP=256), bounces, prism split, volley timing.

const FP = 256
const BALL_MAX = 28
const FLIP_PCT = 3
const VOLLEY_MS = 14000
const SPEEDUP = 106
const STUCK_MS = 900
const STUCK_MIN = 8000

dim bal.on(BALL_MAX - 1)
dim bal.x(BALL_MAX - 1), bal.y(BALL_MAX - 1)
dim bal.vx(BALL_MAX - 1), bal.vy(BALL_MAX - 1)
dim bal.last(BALL_MAX - 1), bal.stuck(BALL_MAX - 1)
dim bal.wc(BALL_MAX - 1), bal.wr(BALL_MAX - 1), bal.wt(BALL_MAX - 1)
dim bal.n = 0

const WEDGE_COOL = 90

dim integer phy_c, phy_r, phy_x, phy_y, phy_nx, phy_ny
dim integer phy_ax, phy_ay, phy_bx, phy_by
dim integer phy_i, phy_j, phy_spd, phy_m

' unit aim vector. ang stays float; the only rounding is the caller's CINT into pixels or FP.
function phy.aimSin(ang as float) as float
  phy.aimSin = sin(ang * 3.14159265 / 180)
end function

function phy.aimCos(ang as float) as float
  phy.aimCos = cos(ang * 3.14159265 / 180)
end function

sub phy.clear()
  local i
  for i = 0 to BALL_MAX - 1
    bal.on(i) = FALSE
    bal.wc(i) = -1
    bal.wr(i) = -1
  next i
  bal.n = 0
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

sub phy.spawn(i, ang as float, spd)
  local float s, c
  s = phy.aimSin(ang)
  c = phy.aimCos(ang)
  bal.on(i) = TRUE
  bal.x(i) = lay.lx * FP
  bal.y(i) = lay.ly * FP
  bal.vx(i) = cint(s * spd * 128)
  bal.vy(i) = -cint(c * spd * 128)
  if bal.vx(i) = 0 and bal.vy(i) = 0 then bal.vy(i) = -spd * 128
  bal.last(i) = timer
  bal.stuck(i) = 0
  bal.wc(i) = -1
  bal.wr(i) = -1
  bal.n = bal.n + 1
end sub

function phy.active()
  local i, n = 0
  for i = 0 to BALL_MAX - 1
    if bal.on(i) then n = n + 1
  next i
  phy.active = n
end function

sub phy.kill(i)
  if not bal.on(i) then exit sub
  bal.on(i) = FALSE
  bal.n = bal.n - 1
  if bal.n < 0 then bal.n = 0
end sub

function phy.cellX(px)
  phy.cellX = (px \ FP - lay.wx) \ lay.cell
end function

function phy.cellY(py)
  phy.cellY = (py \ FP - lay.wy) \ lay.cell
end function

function phy.wallHit(px, py)
  local sx, sy
  sx = px \ FP
  sy = py \ FP
  if sx <= lay.wx or sx >= lay.wx + lay.cols * lay.cell then phy.wallHit = TRUE : exit function
  if sy <= lay.wy then phy.wallHit = TRUE : exit function
  phy.wallHit = FALSE
end function

sub phy.reflectVX(i)
  bal.vx(i) = -bal.vx(i)
end sub

sub phy.reflectVY(i)
  bal.vy(i) = -bal.vy(i)
end sub

dim spk.x(3), spk.y(3), spk.f(3), spk.t(3), spk.n

function phy.maybeFlip(i)
  phy.maybeFlip = FALSE
  if int(rnd * 100) < FLIP_PCT then
    bal.vx(i) = -bal.vx(i)
    bal.vy(i) = -bal.vy(i)
    phy.maybeFlip = TRUE
  end if
end function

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

sub phy.nudge(i)
  bal.vx(i) = (int(rnd * 160) - 80) * 200
  bal.vy(i) = -(120 + int(rnd * 60)) * 200
end sub

' sheet order is TL, TR, BL, BR. The hypotenuse throws the ball away from the solid corner at 45 degrees.
sub phy.wedgeBounce(i, d)
  local sp
  sp = (abs(bal.vx(i)) + abs(bal.vy(i))) \ 2
  if sp < 80 then sp = gm.spdBase \ 2
  select case d
    case 0
      bal.vx(i) = sp
      bal.vy(i) = sp
    case 1
      bal.vx(i) = -sp
      bal.vy(i) = sp
    case 2
      bal.vx(i) = sp
      bal.vy(i) = -sp
    case 3
      bal.vx(i) = -sp
      bal.vy(i) = -sp
  end select
  bal.stuck(i) = 0
end sub

' move the centre out of this cell along the 45 degree exit so the next step cannot re-hit it
sub phy.wedgePush(i, c, r, d)
  phy_ax = lay.wx + c * lay.cell + bd.dx(r)
  phy_ay = lay.wy + r * lay.cell
  phy_bx = bal.x(i) \ FP
  phy_by = bal.y(i) \ FP
  for phy_j = 1 to lay.cell + 6
    if d = 0 or d = 2 then
      phy_bx = phy_bx + 1
    else
      phy_bx = phy_bx - 1
    end if
    if d = 0 or d = 1 then
      phy_by = phy_by + 1
    else
      phy_by = phy_by - 1
    end if
    if phy_bx < phy_ax or phy_bx >= phy_ax + lay.cell then exit for
    if phy_by < phy_ay or phy_by >= phy_ay + lay.cell then exit for
  next phy_j
  if d = 0 or d = 2 then
    phy_bx = phy_bx + 2
  else
    phy_bx = phy_bx - 2
  end if
  if d = 0 or d = 1 then
    phy_by = phy_by + 2
  else
    phy_by = phy_by - 2
  end if
  if phy_bx < lay.wx + 3 then phy_bx = lay.wx + 3
  if phy_bx > lay.wx + lay.cols * lay.cell - 4 then phy_bx = lay.wx + lay.cols * lay.cell - 4
  if phy_by < lay.wy + 3 then phy_by = lay.wy + 3
  if phy_by > lay.floor_y - 3 then phy_by = lay.floor_y - 3
  bal.x(i) = phy_bx * FP + FP \ 2
  bal.y(i) = phy_by * FP
end sub

sub phy.splitPrism(i)
  local j, spd, ax, ay
  if gm.prismUsed then exit sub
  gm.prismUsed = TRUE
  j = phy.slot()
  if j < 0 then exit sub
  spd = abs(bal.vx(i)) + abs(bal.vy(i))
  if spd < 200 then spd = gm.spdBase
  ax = (bal.vx(i) * 7) \ 10
  ay = (bal.vy(i) * 7) \ 10
  bal.vx(i) = -ay
  bal.vy(i) = ax
  bal.on(j) = TRUE
  bal.x(j) = bal.x(i)
  bal.y(j) = bal.y(i)
  bal.vx(j) = ay
  bal.vy(j) = -ax
  bal.last(j) = timer
  bal.stuck(j) = 0
  bal.wc(j) = -1
  bal.wr(j) = -1
  bal.n = bal.n + 1
end sub

sub phy.cellCollide(i)
  phy_r = phy.cellY(bal.y(i))
  phy_c = bal.x(i) \ FP - lay.wx
  if phy_r >= 0 and phy_r < lay.rows then phy_c = phy_c - bd.dx(phy_r)
  phy_c = phy_c \ lay.cell
  if not bd.inWell(phy_c, phy_r) then exit sub
  if bd.typ(phy_c, phy_r) = T_BLOCK then
    phy_ax = lay.wx + phy_c * lay.cell
    phy_ay = lay.wy + phy_r * lay.cell
    phy_bx = bal.x(i) \ FP
    phy_by = bal.y(i) \ FP
  phy_nx = abs(phy_bx - phy_ax)
  phy_ny = abs(phy_by - phy_ay)
    if phy_nx < phy_ny then
      phy.reflectVX(i)
    else
      phy.reflectVY(i)
    end if
    phy.spark(phy_bx, phy_by, phy.maybeFlip(i))
    bd.hitBlock(phy_c, phy_r)
    gm.hits = gm.hits + 1
    gm.score = gm.score + 1
    exit sub
  end if
  if bd.typ(phy_c, phy_r) = T_WEDGE then
    if bal.wc(i) = phy_c and bal.wr(i) = phy_r then
      if timer - bal.wt(i) < WEDGE_COOL then exit sub
    end if
    phy_ax = lay.wx + phy_c * lay.cell + bd.dx(phy_r)
    phy_ay = lay.wy + phy_r * lay.cell
    phy_bx = bal.x(i) \ FP - phy_ax
    phy_by = bal.y(i) \ FP - phy_ay
    phy_m = lay.cell - 1
    phy_nx = 0
    if bd.dir(phy_c, phy_r) = 0 then
      if phy_bx + phy_by <= phy_m + 2 then phy_nx = 1
    elseif bd.dir(phy_c, phy_r) = 1 then
      if phy_by <= phy_bx + 2 then phy_nx = 1
    elseif bd.dir(phy_c, phy_r) = 2 then
      if phy_by + 2 >= phy_bx then phy_nx = 1
    else
      if phy_bx + phy_by >= phy_m - 2 then phy_nx = 1
    end if
    if phy_nx = 0 then exit sub
    phy_spd = bd.dir(phy_c, phy_r)
    phy.wedgeBounce(i, phy_spd)
    phy.wedgePush(i, phy_c, phy_r, phy_spd)
    bal.wc(i) = phy_c
    bal.wr(i) = phy_r
    bal.wt(i) = timer
    bd.wedgeHit(phy_c, phy_r)
    exit sub
  end if
  if bd.typ(phy_c, phy_r) = T_PRISM then
    phy.splitPrism(i)
    bd.typ(phy_c, phy_r) = T_EMPTY
    bd.dirty = TRUE
    exit sub
  end if
  if bd.typ(phy_c, phy_r) = T_PLUS then
    if gm.reserve < 99 then gm.reserve = gm.reserve + 1
    bd.typ(phy_c, phy_r) = T_EMPTY
    bd.dirty = TRUE
    phy.reflectVY(i)
  end if
end sub

sub phy.stepOne(i, dt)
  local nx, ny, sp
  if not bal.on(i) then exit sub
  nx = bal.x(i) + (bal.vx(i) * dt) \ 1000
  ny = bal.y(i) + (bal.vy(i) * dt) \ 1000
  if phy.wallHit(nx, bal.y(i)) then
    phy.reflectVX(i)
    nx = bal.x(i) + (bal.vx(i) * dt) \ 1000
  end if
  if ny < lay.wy * FP then
    phy.reflectVY(i)
    ny = bal.y(i) + (bal.vy(i) * dt) \ 1000
  end if
  bal.x(i) = nx
  bal.y(i) = ny
  phy.cellCollide(i)
  if phy.cellY(bal.y(i)) >= lay.kill_row and bal.vy(i) > 0 then
    if not gm.landSet then
      gm.landSet = TRUE
      gm.landX = bal.x(i) \ FP
    end if
    phy.kill(i)
    exit sub
  end if
  if bal.y(i) \ FP > lay.floor_y + 40 then
    phy.kill(i)
    exit sub
  end if
  sp = abs(bal.vx(i)) + abs(bal.vy(i))
  if sp < STUCK_MIN then
    bal.stuck(i) = bal.stuck(i) + dt
    if bal.stuck(i) > STUCK_MS then phy.nudge(i)
  else
    bal.stuck(i) = 0
  end if
end sub

sub phy.step(dt)
  local i
  if gm.volleyT > 0 and timer - gm.volleyT > VOLLEY_MS then
    for i = 0 to BALL_MAX - 1
      if bal.on(i) then
        bal.vx(i) = (bal.vx(i) * SPEEDUP) \ 100
        bal.vy(i) = (bal.vy(i) * SPEEDUP) \ 100
      end if
    next i
    gm.volleyT = timer
  end if
  for i = 0 to BALL_MAX - 1
    if bal.on(i) then phy.stepOne(i, dt)
  next i
end sub

sub phy.drawBall(i)
  local px, py
  if not bal.on(i) then exit sub
  px = bal.x(i) \ FP
  py = bal.y(i) \ FP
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

sub phy.fireSwarm()
  local float ang
  local i, n, spd, spread
  phy.clear()
  gm.prismUsed = FALSE
  n = gm.reserve
  if n < 1 then n = 1
  gm.reserve = 0
  spd = gm.spdBase
  spread = 8
  ang = gm.aimAng
  for i = 0 to n - 1
    phy_j = phy.slot()
    if phy_j < 0 then exit for
    phy.spawn(phy_j, ang, spd)
    bal.x(phy_j) = bal.x(phy_j) + cint(phy.aimSin(ang) * i * 14 * FP)
    bal.y(phy_j) = bal.y(phy_j) - cint(phy.aimCos(ang) * i * 14 * FP)
  next i
  gm.volleyT = timer
  gm.ballsRef = n
  gm.phase = PH_VOLLEY
end sub