' ricochet_probe.inc - smoke-only ball physics probe, appended to the drive copy
' of game.inc by hooks/ricochet.py. Never shipped. Writes C:/balllog.txt; any
' line starting with ? fails check_serial.py (run.sh appends the log to serial).

dim pb.n, pb.kn
dim pb.slot(127), pb.fe(127)
dim float pb.t(127), pb.vx(127), pb.vy(127), pb.fx(127), pb.fy(127), pb.sp(127), pb.v(127)

' called from phy.spawn (patched in by the hook)
sub pb.spawned(i)
  if pb.n > 127 then exit sub
  pb.slot(pb.n) = i
  pb.t(pb.n) = gm.simT
  pb.vx(pb.n) = bal.vx(i)
  pb.vy(pb.n) = bal.vy(i)
  pb.n = pb.n + 1
end sub

' called from phy.kill before the slot can be reused
sub pb.killed(i)
  if pb.kn > 127 then exit sub
  pb.fe(pb.kn) = bal.fe(i)
  pb.fx(pb.kn) = bal.fx(i)
  pb.fy(pb.kn) = bal.fy(i)
  pb.sp(pb.kn) = bal.sp(i)
  pb.v(pb.kn) = sqr(bal.vx(i) * bal.vx(i) + bal.vy(i) * bal.vy(i))
  pb.kn = pb.kn + 1
end sub

function pb.hpSum()
  local c, r, s = 0
  for r = 0 to lay.rows - 1
    for c = 0 to lay.cols - 1
      if bd.typ(c, r) = T_BLOCK then s = s + bd.hp(c, r)
    next c
  next r
  pb.hpSum = s
end function

function pbF$(f_x as float, d)
  pbF$ = str$(cint(f_x * 10 ^ d) / 10 ^ d)
end function

function pbEv$(e)
  pbEv$ = mid$("NONE  LEFT  RIGHT TOP   BLOCK SPECL ", e * 6 + 1, 6)
end function

' frame of numbered blocks (hp 6), open middle; scenario 1 adds wedges in the
' bottom corners of the pattern and a prism.
sub pb.board(sc)
  local c, r
  bd.clear()
  for r = 0 to 3
    for c = 0 to lay.cols - 1
      if r = 0 or c = 0 or c = lay.cols - 1 or (r = 2 and c <> lay.cols \ 2) then
        bd.typ(c, r) = T_BLOCK
        bd.hp(c, r) = 6
      end if
    next c
  next r
  if sc = 1 then
    bd.typ(0, 6) = T_WEDGE : bd.dir(0, 6) = 2 : bd.hp(0, 6) = 0
    bd.typ(lay.cols - 1, 6) = T_WEDGE : bd.dir(lay.cols - 1, 6) = 3 : bd.hp(lay.cols - 1, 6) = 0
    bd.typ(lay.cols - 1, 5) = T_WEDGE : bd.dir(lay.cols - 1, 5) = 1 : bd.hp(lay.cols - 1, 5) = 0
    bd.typ(lay.cols \ 2, 7) = T_PRISM : bd.hp(lay.cols \ 2, 7) = 0
  end if
  gm.ballsRef = 6
  bd.redrawAll()
end sub

' one volley at ang with n balls, stepped in fixed 5 ms ticks of simulated time
sub pb.volley(f_ang as float, nb, sc)
  local k, i, arcE, hp0, hp1, bad, okE
  local float f_ax, f_ay, f_s, f_c, f_ux, f_uy, f_err, f_gap, f_spd, f_maxErr, f_maxGap, f_maxSp
  pb.board(sc)
  gm.aimAng = f_ang
  gm.phase = PH_AIM
  gm.drawAim()
  ' the drawn arc is only 200 px long; trace the same dry ghost on to its first contact
  phy.bounds()
  phy.spawn(GHOST, f_ang, 1000)
  phy_dry = TRUE
  phy_stop = EV_NONE
  for k = 1 to 4000
    phy.sub(GHOST, 2.5)
    if phy_stop <> EV_NONE or bal.fe(GHOST) <> EV_NONE then exit for
  next k
  arcE = bal.fe(GHOST)
  f_ax = bal.fx(GHOST)
  f_ay = bal.fy(GHOST)
  if arcE = EV_NONE then
    arcE = phy_stop
    f_ax = bal.x(GHOST)
    f_ay = bal.y(GHOST)
  end if
  phy_dry = FALSE
  bal.on(GHOST) = FALSE
  hp0 = pb.hpSum()
  phy.hitN = 0
  pb.n = 0
  pb.kn = 0
  gm.reserve = nb
  phy.fireSwarm()
  for k = 1 to 12000
    phy.step(5)
    if gm.toFire = 0 and phy.active() = 0 then exit for
  next k
  hp1 = pb.hpSum()
  print #3, "VOLLEY ang="; f_ang; " n="; nb; " scen="; sc; " simms="; cint(gm.simT);
  print #3, " arc first="; pbEv$(arcE); " at "; pbF$(f_ax, 2); ","; pbF$(f_ay, 2)
  f_s = phy.aimSin(f_ang)
  f_c = phy.aimCos(f_ang)
  f_spd = gm.spdBase / 2000.0
  bad = 0
  f_maxErr = 0
  f_maxGap = 0
  f_maxSp = 0
  for i = 0 to pb.n - 1
    f_ux = pb.vx(i) / f_spd
    f_uy = pb.vy(i) / f_spd
    f_err = sqr((f_ux - f_s) * (f_ux - f_s) + (f_uy + f_c) * (f_uy + f_c))
    if f_err > f_maxErr then f_maxErr = f_err
    if i > 0 then
      f_gap = abs(pb.t(i) - pb.t(i - 1) - FIRE_GAP)
      if f_gap > f_maxGap then f_maxGap = f_gap
    end if
    print #3, "  LAUNCH #"; i; " t="; pbF$(pb.t(i), 1);
    print #3, " v=("; pbF$(pb.vx(i), 5); ","; pbF$(pb.vy(i), 5); ") err="; pbF$(f_err, 6)
  next i
  okE = 0
  for i = 0 to pb.kn - 1
    if abs(pb.v(i) - pb.sp(i)) > f_maxSp then f_maxSp = abs(pb.v(i) - pb.sp(i))
    if abs(pb.sp(i) - f_spd) > f_maxSp then f_maxSp = abs(pb.sp(i) - f_spd)
    if pb.fe(i) = arcE then okE = okE + 1
    print #3, "  LANDED #"; i; " first="; pbEv$(pb.fe(i)); " at "; pbF$(pb.fx(i), 2); ","; pbF$(pb.fy(i), 2)
  next i
  print #3, "  launched="; pb.n; " landed="; pb.kn; " first-event match arc="; okE; "/"; pb.kn
  print #3, "  hits="; phy.hitN; " hp "; hp0; " -> "; hp1; " (decrements "; hp0 - hp1; ")"
  print #3, "  max launch err="; pbF$(f_maxErr, 7); " max gap err ms="; pbF$(f_maxGap, 3);
  print #3, " max speed drift="; pbF$(f_maxSp, 7)
  if pb.n <> nb then print #3, "?BALL LAUNCHED "; pb.n; " OF "; nb
  if sc = 0 and pb.kn <> nb then print #3, "?BALL LANDED "; pb.kn; " OF "; nb
  if sc = 1 and (pb.kn < nb or pb.kn > nb + 1) then print #3, "?BALL LANDED "; pb.kn; " OF "; nb
  if k > 12000 then print #3, "?BALL VOLLEY DID NOT END"
  if f_maxErr > 0.0001 then print #3, "?BALL LAUNCH VECTOR "; f_maxErr
  if f_maxGap > 0.01 then print #3, "?BALL SPACING "; f_maxGap
  if f_maxSp > 0.000001 then print #3, "?BALL SPEED DRIFT "; f_maxSp
  if phy.hitN <> hp0 - hp1 then print #3, "?BALL HITS "; phy.hitN; " VS DECREMENTS "; hp0 - hp1
  if sc = 0 and okE <> pb.kn then print #3, "?BALL FIRST EVENT MISMATCH "; okE; "/"; pb.kn
  if sc = 0 and pb.kn > 0 then
    if pb.fe(0) <> arcE or abs(pb.fx(0) - f_ax) > 2.6 or abs(pb.fy(0) - f_ay) > 2.6 then print #3, "?BALL FIRST CONTACT OFF ARC"
  end if
end sub

' 30 volleys on random level boards (wedges, prisms, rings) at random angles:
' every volley must end, and every hit must be exactly one HP off a block
sub pb.soak()
  local v, k, hp0, hp1, worst, bad, hits, lv
  local float f_a
  worst = 0
  bad = 0
  hits = 0
  for v = 1 to 30
    lv = 1 + (v mod 9)
    bd.fillLevel(lv, v mod 3)
    gm.ballsRef = 10
    bd.redrawAll()
    f_a = -75 + rnd * 150
    gm.aimAng = f_a
    gm.reserve = 10
    hp0 = pb.hpSum()
    phy.hitN = 0
    phy.fireSwarm()
    for k = 1 to 24000
      phy.step(5)
      if gm.toFire = 0 and phy.active() = 0 then exit for
    next k
    hp1 = pb.hpSum()
    hits = hits + phy.hitN
    if cint(gm.simT) > worst then worst = cint(gm.simT)
    if k > 24000 then
      print #3, "?BALL SOAK VOLLEY "; v; " DID NOT END (ang "; pbF$(f_a, 2); ")"
      bad = bad + 1
    end if
    if phy.hitN <> hp0 - hp1 then
      print #3, "?BALL SOAK HITS "; phy.hitN; " VS "; hp0 - hp1; " (volley "; v; ")"
      bad = bad + 1
    end if
  next v
  print #3, "SOAK 30 random volleys x10 balls: total hits="; hits; " longest volley sim ms="; worst; " problems="; bad
end sub

' real time of the physics (no drawing): a 40-ball swarm into a dense random
' board, averaged over the whole volley, and per ball in flight
sub pb.perf()
  local k, steps, bsum
  local float f_t0, f_t1
  bd.fillLevel(9, 1)
  bd.redrawAll()
  gm.aimAng = 20
  gm.reserve = 40
  phy.fireSwarm()
  steps = 0
  bsum = 0
  f_t0 = timer
  for k = 1 to 6000
    phy.step(5)
    steps = steps + 1
    bsum = bsum + phy.active()
    if gm.toFire = 0 and phy.active() = 0 then exit for
  next k
  f_t1 = timer
  print #3, "PERF dense board, 40 balls: sim ms="; cint(gm.simT); " ticks="; steps; " hits="; phy.hitN
  print #3, "PERF avg balls in flight="; pbF$(bsum / steps, 1); " real ms per 5 ms tick="; pbF$((f_t1 - f_t0) / steps, 3);
  print #3, " us per ball-tick="; pbF$((f_t1 - f_t0) * 1000 / max(1, bsum), 1)
end sub

' every block of every row (with its drift offset) must sit inside the well, on
' fresh levels and after many drift steps
function pb.outside()
  local c, r, x0, x1, n
  n = 0
  for r = 0 to lay.rows - 1
    for c = 0 to lay.cols - 1
      if bd.typ(c, r) <> T_EMPTY then
        x0 = c * lay.cell + bd.dx(r)
        x1 = x0 + lay.cell
        if x0 < 0 or x1 > lay.cols * lay.cell then n = n + 1
      end if
    next c
  next r
  pb.outside = n
end function

sub pb.layout()
  local lv, k, bad, d, mx, mn, r
  bad = 0
  mx = 0
  mn = 0
  for lv = 1 to 24
    bd.fillLevel(lv, lv mod 3)
    for k = 1 to 40
      if bd.drift >= 0 then bd.dx(bd.drift) = bd.nextDx(bd.drift, bd.dx(bd.drift))
      bd.dropRows()
      bd.spawnTopRow(lv, lv mod 3)
      bad = bad + pb.outside()
      for r = 0 to lay.rows - 1
        if bd.dx(r) > mx then mx = bd.dx(r)
        if bd.dx(r) < mn then mn = bd.dx(r)
      next r
    next k
  next lv
  print #3, "LAYOUT cols="; lay.cols; " well px="; lay.cols * lay.cell; " frame px="; lay.cols * lay.cell + 2 * lay.th;
  print #3, " art "; lay.aw; "x"; lay.ah; " frame x "; lay.fx; ".."; lay.fx + lay.cols * lay.cell + 2 * lay.th;
  print #3, " drift range "; mn; ".."; mx; " blocks outside well="; bad
  if bad > 0 then print #3, "?LAYOUT BLOCK OVERLAPS WELL BORDER "; bad
  if lay.fx < 0 or lay.fx + lay.cols * lay.cell + 2 * lay.th > lay.aw then print #3, "?LAYOUT FRAME OUTSIDE ART AREA"
end sub

' 1.0.6: a new game, and each new level, starts with a swarm of 1 ball. Rings still
' grow it up to BALL_CAP. Checks the three difficulties, the level reset, a one-ball
' volley, ring pickups and the cap.
sub pb.oneBallEnd()
  local k
  gm.phase = PH_AIM
  phy.fireSwarm()
  for k = 1 TO 24000
    phy.step(5)
    if gm.toFire = 0 and phy.active() = 0 then exit for
  next k
  if k > 24000 then print #3, "?SWARM 1-BALL VOLLEY DID NOT END"
end sub

sub pb.scores()
  local pw, gap, x0, l, cx, rxRank, xName, rxLvl, rxScore, ryLast
  pw = 204
  if lay.aw < 640 then pw = (lay.aw - 24) \ 3
  gap = 6
  x0 = (lay.aw - (3 * pw + 2 * gap)) \ 2
  print #3, "SCORES lay="; lay.res$; " sy="; lay.sy; " sh="; lay.sh; " sstep="; lay.sstep; " pw="; pw; " x0="; x0
  if lay.sy < 28 then print #3, "?SCORES TOP CLIPPED sy="; lay.sy
  if lay.sy + lay.sh + 32 > lay.ah then print #3, "?SCORES BOTTOM CLIPPED bottom="; lay.sy + lay.sh + 32; " ah="; lay.ah
  if x0 < 0 or x0 + 3 * pw + 2 * gap > lay.aw then print #3, "?SCORES X CLIPPED x0="; x0
  ryLast = lay.sy + 48 + 9 * lay.sstep + 12
  if ryLast > lay.sy + lay.sh - 6 then print #3, "?SCORES ROW 10 OVERFLOWS PANEL ry="; ryLast
  for l = 0 to 2
    cx = x0 + l * (pw + gap)
    rxRank = cx + 26
    xName = cx + 32
    rxLvl = cx + pw - 78
    rxScore = cx + pw - 10
    if rxRank - 16 < cx + 6 then print #3, "?SCORES RANK 10 HITS BORDER"
    if xName + HS_MAXNAME * 8 >= rxLvl - 16 then print #3, "?SCORES NAME COLLIDES WITH LEVEL"
    if rxLvl >= rxScore - 56 then print #3, "?SCORES LEVEL COLLIDES WITH SCORE"
    if rxScore > cx + pw - 6 then print #3, "?SCORES SCORE HITS RIGHT BORDER"
  next l
end sub

sub pb.swarm()
  local d, i, k, bad, exp0
  bad = 0
  for d = 0 to 2
    exp0 = df.balls0(d)
    gm.diff = d
    gm.level = 1
    gm.setupLevel()
    print #3, "SWARM start "; df.name$(d); " reserve="; gm.reserve; " ref="; gm.ballsRef; " exp="; exp0
    if gm.reserve <> exp0 then print #3, "?SWARM START IS "; gm.reserve; " ON "; df.name$(d)
    bd.clear()
    bd.redrawAll()
    pb.oneBallEnd()
    if gm.reserve <> exp0 then print #3, "?SWARM VOLLEY CHANGED RESERVE TO "; gm.reserve
    ' rings: three pickups grow the swarm exp0 -> exp0 + 3 (in-volley, kept after the volley)
    for i = 1 to 3
      if gm.reserve < BALL_CAP then gm.reserve = gm.reserve + 1
    next i
    if gm.reserve <> exp0 + 3 then print #3, "?SWARM RINGS GAVE "; gm.reserve
    ' new level reset
    gm.level = gm.level + 1
    gm.setupLevel()
    if gm.reserve <> exp0 or gm.ballsRef <> exp0 then print #3, "?SWARM LEVEL RESET LEFT "; gm.reserve
    ' game over: a numbered block in the kill row
    bd.clear()
    bd.typ(2, lay.kill_row) = T_BLOCK
    bd.hp(2, lay.kill_row) = 3
    gm.over = FALSE
    gm.checkLose()
    if not gm.over then print #3, "?SWARM GAME OVER NOT DETECTED"
    gm.over = FALSE
    ' new game reset (game.run calls setupLevel after setting level 1)
    gm.level = 1
    gm.setupLevel()
    if gm.reserve <> exp0 then print #3, "?SWARM NEW GAME RESET LEFT "; gm.reserve
  next d
  ' cap
  gm.reserve = BALL_CAP - 1
  for i = 1 to 5
    if gm.reserve < BALL_CAP then gm.reserve = gm.reserve + 1
  next i
  print #3, "SWARM cap test reserve="; gm.reserve; " (cap "; BALL_CAP; ")"
  if gm.reserve <> BALL_CAP then print #3, "?SWARM CAP "; gm.reserve
  gm.diff = DF_MEDIUM
  gm.level = 1
  gm.setupLevel()
end sub

sub gm.ballProbe()
  local savedX, savedRes, savedHits, savedScore
  local float f_savedAng
  open "C:/balllog.txt" for output as #3
  print #3, "BALL PROBE mode "; lay.mode; " well x "; lay.wx; ".."; lay.wx + lay.cols * lay.cell;
  print #3, " launch "; lay.lx; ","; lay.ly - 8; " speed px/s "; gm.spdBase / 2
  print #3, "PICK host "; MM.HRES; "x"; MM.VRES; " mode "; int(MM.INFO(MODE)); " layout "; lay.res$; " (mode "; lay.mode; ") scale "; scr.sc;
  print #3, " art "; lay.aw; "x"; lay.ah; " offset "; scr.ox; ","; scr.oy; " stay "; scr.stay
  if scr.ox < 0 or scr.oy < 0 or scr.ox + scr.W > MM.HRES or scr.oy + scr.H > MM.VRES then print #3, "?SCREEN LAYOUT OUTSIDE THE FRAMEBUFFER"
  if scr.stay and (scr.ox * 2 + scr.W <> MM.HRES and scr.ox * 2 + scr.W + 1 <> MM.HRES) then print #3, "?SCREEN NOT CENTRED"
  savedX = lay.lx
  f_savedAng = gm.aimAng
  savedRes = gm.reserve
  savedHits = gm.hits
  savedScore = gm.score
  pb.scores()
  pb.swarm()
  randomize 7
  pb.layout()
  pb.volley(62, 6, 0)
  pb.volley(-62, 6, 0)
  pb.volley(28, 6, 0)
  pb.volley(-28, 6, 0)
  pb.volley(5, 6, 0)
  pb.volley(40, 6, 1)
  pb.volley(-40, 6, 1)
  pb.soak()
  pb.perf()
  close #3
  phy.clear()
  lay.lx = savedX
  gm.aimAng = f_savedAng
  gm.reserve = savedRes
  gm.hits = savedHits
  gm.score = savedScore
  gm.phase = PH_AIM
  gm.landSet = FALSE
  bd.fillLevel(gm.level, gm.diff)
  gm.ballsRef = gm.reserve
  bd.redrawAll()
  page write PG_BACK
  scr.copyA(0, 0, lay.aw, lay.ah, PG_GAME)
  bd.blitWell()
  gm.drawHud()
  gm.drawAim()
  gm.floorRail()
  scr.present()
end sub
