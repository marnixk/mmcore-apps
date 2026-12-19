' game.inc - Santa's Sleigh flight, scrolling alpine village, wind, gifts, hazards & pickups.
'
' Performance architecture:
'   - Static twilight sky + mountains + distant pines + snow bank stay on PG_GAME.
'   - Every frame updates ONLY dirty rectangles in the sky (sleigh, gifts, soot, pickups,
'     sparkles, snowflakes) plus the lower village strip (y >= lay.vill_y).
'   - Zero full-screen PAGE COPY during flight.
'   - ON KEY + SETTICK (10 ms) updates state on fixed 25 ms steps; main loop draws only.

const STEP_MS = 25
const MAX_OBJ = 10
const MAX_GIFT = 6
const MAX_SOOT = 8
const MAX_SPARK = 6
const MAX_PICK = 2
const MAX_SNOW = 16

' Village object kinds
const OBJ_NONE = -1, OBJ_CH0 = 0, OBJ_CH1 = 1, OBJ_CH2 = 2, OBJ_PINE = 3, OBJ_STEEP = 4
' Chimney states
const CH_LIT = 0, CH_GOLD = 1, CH_DONE = 2, CH_SMOKE = 3

' Game state
dim gm.diff, gm.town, gm.score, gm.bells, gm.maxBells
dim gm.delivered, gm.target, gm.hits, gm.drops, gm.misses, gm.maxMisses
dim gm.streak, gm.bestStreak, gm.invuln
dim gm.over, gm.cleared, gm.wantQuit, gm.inDlg, gm.drawing, gm.frameDirty
dim gm.bellsDirty, gm.tickCount, gm.dropCd, gm.nextPickCd, gm.windTimer
dim string gm.overReason$ length 32
dim float gm.cruise, gm.wind, gm.windTarget, gm.due

' Sleigh state
dim float sl.x, sl.y
dim sl.ox, sl.oy, sl.frame

' Village scrolling objects
dim obj.on(MAX_OBJ - 1), obj.kind(MAX_OBJ - 1), obj.w(MAX_OBJ - 1), obj.h(MAX_OBJ - 1)
dim float obj.x(MAX_OBJ - 1)
dim obj.y(MAX_OBJ - 1), obj.chim(MAX_OBJ - 1), obj.chOffX(MAX_OBJ - 1)
dim obj.sock(MAX_OBJ - 1), obj.sootCd(MAX_OBJ - 1)

' Falling gifts
dim gf.on(MAX_GIFT - 1), gf.st(MAX_GIFT - 1)
dim float gf.x(MAX_GIFT - 1), gf.y(MAX_GIFT - 1), gf.vx(MAX_GIFT - 1), gf.vy(MAX_GIFT - 1)
dim gf.ox(MAX_GIFT - 1), gf.oy(MAX_GIFT - 1), gf.wasOn(MAX_GIFT - 1)

' Rising soot puffs
dim st.on(MAX_SOOT - 1), st.age(MAX_SOOT - 1)
dim float st.x(MAX_SOOT - 1), st.y(MAX_SOOT - 1)
dim st.ox(MAX_SOOT - 1), st.oy(MAX_SOOT - 1), st.wasOn(MAX_SOOT - 1)

' Delivery sparkles
dim sp.on(MAX_SPARK - 1), sp.age(MAX_SPARK - 1), sp.x(MAX_SPARK - 1), sp.y(MAX_SPARK - 1), sp.wasOn(MAX_SPARK - 1)

' Floating milk & cookies pickups
dim pk.on(MAX_PICK - 1), pk.phase(MAX_PICK - 1)
dim float pk.x(MAX_PICK - 1), pk.y(MAX_PICK - 1), pk.by(MAX_PICK - 1)
dim pk.ox(MAX_PICK - 1), pk.oy(MAX_PICK - 1), pk.wasOn(MAX_PICK - 1)

' Parallax snowflakes
dim float sn.x(MAX_SNOW - 1), sn.y(MAX_SNOW - 1), sn.vy(MAX_SNOW - 1)
dim sn.sz(MAX_SNOW - 1), sn.ox(MAX_SNOW - 1), sn.oy(MAX_SNOW - 1)

' Hot-loop module-level temps (avoid LOCAL in ticks/draw)
dim integer g_i, g_j, g_x, g_y, g_cx, g_cy, g_ws, g_steps, g_slot, g_sx, g_sy
dim integer g_hx0, g_hy0, g_hx1, g_hy1, g_ox0, g_oy0, g_ox1, g_oy1, g_pad, g_mult, g_pts
dim float g_now, g_rx, g_gap, g_wmax

sub gm.handlersOn()
  key.reset()
  gm.due = timer + STEP_MS
  on key key.onKey
  settick 10, gm.onTick
end sub

sub gm.handlersOff()
  settick 0, gm.onTick
  on key 0
end sub

sub gm.clearEntities()
  local i
  for i = 0 to MAX_OBJ - 1
    obj.on(i) = FALSE
  next i
  for i = 0 to MAX_GIFT - 1
    gf.on(i) = FALSE : gf.wasOn(i) = FALSE
  next i
  for i = 0 to MAX_SOOT - 1
    st.on(i) = FALSE : st.wasOn(i) = FALSE
  next i
  for i = 0 to MAX_SPARK - 1
    sp.on(i) = FALSE : sp.wasOn(i) = FALSE
  next i
  for i = 0 to MAX_PICK - 1
    pk.on(i) = FALSE : pk.wasOn(i) = FALSE
  next i
end sub

sub gm.initSnow()
  local i
  for i = 0 to MAX_SNOW - 1
    sn.x(i) = rnd * lay.aw
    sn.y(i) = rnd * (lay.gy - 12)
    sn.vy(i) = 0.45 + rnd * 0.65
    sn.sz(i) = (i mod 3 = 0)
    sn.ox(i) = int(sn.x(i))
    sn.oy(i) = int(sn.y(i))
  next i
end sub

sub gm.spawnObject(atX as float)
  local slot, k, r, chKind
  slot = -1
  for k = 0 to MAX_OBJ - 1
    if not obj.on(k) then
      slot = k
      exit for
    end if
  next k
  if slot < 0 then exit sub

  r = int(rnd * 100)
  ' Hazard probability scales with difficulty & town
  if r < df.hazPct(gm.diff) + min(12, (gm.town - 1) * 2) then
    if int(rnd * 100) < 55 then
      obj.kind(slot) = OBJ_PINE
      obj.w(slot) = HP_W : obj.h(slot) = HP_H
    else
      obj.kind(slot) = OBJ_STEEP
      obj.w(slot) = HS_W : obj.h(slot) = HS_H
    end if
    obj.chim(slot) = -1
    obj.sock(slot) = FALSE
  else
    k = int(rnd * 3)
    obj.kind(slot) = k
    if k = OBJ_CH0 then
      obj.w(slot) = H0_W : obj.h(slot) = H0_H : obj.chOffX(slot) = 44
    elseif k = OBJ_CH1 then
      obj.w(slot) = H1_W : obj.h(slot) = H1_H : obj.chOffX(slot) = 54
    else
      obj.w(slot) = H2_W : obj.h(slot) = H2_H : obj.chOffX(slot) = 22
    end if
    r = int(rnd * 100)
    if r < 18 then
      chKind = CH_GOLD
    elseif r < 18 + df.smokePct(gm.diff) then
      chKind = CH_SMOKE
    else
      chKind = CH_LIT
    end if
    obj.chim(slot) = chKind
    obj.sock(slot) = (int(rnd * 100) < 42)
    obj.sootCd(slot) = 18 + int(rnd * 28)
  end if
  obj.x(slot) = atX
  obj.y(slot) = lay.gy - obj.h(slot) + 2
  obj.on(slot) = TRUE
end sub

sub gm.seedVillage()
  local float xcur
  xcur = 70.0
  do while xcur < lay.aw + 120
    gm.spawnObject(xcur)
    xcur = xcur + 84 + int(rnd * 32)
  loop
end sub

sub gm.pickWind()
  local float wmax
  wmax = df.windMax(gm.diff)
  gm.windTarget = (rnd * 2.0 - 1.0) * wmax
  if abs(gm.windTarget) < 0.12 and gm.diff > DF_EASY then
    if rnd < 0.5 then gm.windTarget = -0.25 else gm.windTarget = 0.25
  end if
end sub

sub gm.setupTown()
  gm.clearEntities()
  gm.delivered = 0
  gm.target = df.target0(gm.diff) + (gm.town - 1) * 2
  gm.cruise = df.spd0(gm.diff) + min(1.1, (gm.town - 1) * 0.16)
  gm.pickWind()
  gm.wind = gm.windTarget
  gm.windTimer = 180 + int(rnd * 140)
  gm.nextPickCd = 160 + int(rnd * 140)
  gm.dropCd = 0
  gm.cleared = FALSE
  sl.x = 74.0
  sl.y = lay.fly_min + 46.0
  sl.ox = int(sl.x) : sl.oy = int(sl.y)
  sl.frame = 0
  gm.bellsDirty = TRUE
  gm.seedVillage()
  gm.initSnow()
  page copy PG_GAME to PG_BACK
  page write PG_BACK
  gm.drawAllInitial()
  scr.present()
end sub

sub gm.spawnGift()
  local i
  if gm.dropCd > 0 then exit sub
  for i = 0 to MAX_GIFT - 1
    if not gf.on(i) then
      gf.on(i) = TRUE
      gf.wasOn(i) = FALSE
      gf.st(i) = int(rnd * 3)
      gf.x(i) = sl.x + 18.0
      gf.y(i) = sl.y + SLEIGH_H - 6.0
      gf.vx(i) = gm.cruise * 0.35
      if key.ah(3) then gf.vx(i) = gf.vx(i) + 0.55
      if key.ah(2) then gf.vx(i) = gf.vx(i) - 0.35
      gf.vy(i) = 1.05
      gf.ox(i) = int(gf.x(i))
      gf.oy(i) = int(gf.y(i))
      gm.dropCd = 10
      gm.drops = gm.drops + 1
      exit sub
    end if
  next i
end sub

sub gm.spawnSpark(sx, sy)
  for g_j = 0 to MAX_SPARK - 1
    if not sp.on(g_j) then
      sp.on(g_j) = TRUE
      sp.wasOn(g_j) = FALSE
      sp.x(g_j) = sx - SPARK_SZ \ 2
      sp.y(g_j) = sy - SPARK_SZ \ 2
      sp.age(g_j) = 0
      exit sub
    end if
  next g_j
end sub

sub gm.spawnSoot(sx as float, sy as float)
  for g_j = 0 to MAX_SOOT - 1
    if not st.on(g_j) then
      st.on(g_j) = TRUE
      st.wasOn(g_j) = FALSE
      st.x(g_j) = sx
      st.y(g_j) = sy
      st.ox(g_j) = int(sx)
      st.oy(g_j) = int(sy)
      st.age(g_j) = 0
      exit sub
    end if
  next g_j
end sub

sub gm.spawnPickup()
  for g_j = 0 to MAX_PICK - 1
    if not pk.on(g_j) then
      pk.on(g_j) = TRUE
      pk.wasOn(g_j) = FALSE
      pk.x(g_j) = lay.aw + 12.0
      pk.by(g_j) = lay.fly_min + 22.0 + rnd * (lay.fly_max - lay.fly_min - 52.0)
      pk.y(g_j) = pk.by(g_j)
      pk.ox(g_j) = int(pk.x(g_j))
      pk.oy(g_j) = int(pk.y(g_j))
      pk.phase(g_j) = int(rnd * 60)
      exit sub
    end if
  next g_j
end sub

sub gm.hurtSleigh()
  if gm.invuln > 0 then exit sub
  gm.bells = gm.bells - 1
  gm.streak = 0
  gm.invuln = 60
  gm.bellsDirty = TRUE
  gm.spawnSpark(int(sl.x) + 34, int(sl.y) + 14)
  if gm.bells <= 0 then
    gm.over = TRUE
    gm.overReason$ = "OUT OF SLEIGH BELLS"
  end if
end sub

sub gm.stepOnce()
  gm.tickCount = gm.tickCount + 1
  if gm.dropCd > 0 then gm.dropCd = gm.dropCd - 1
  if gm.invuln > 0 then gm.invuln = gm.invuln - 1
  if (gm.tickCount mod 6) = 0 then sl.frame = 1 - sl.frame

  ' Gusting wind on Medium and Hard
  if gm.diff > DF_EASY then
    gm.windTimer = gm.windTimer - 1
    if gm.windTimer <= 0 then
      gm.pickWind()
      gm.windTimer = 150 + int(rnd * 140)
    end if
    if gm.wind < gm.windTarget then
      gm.wind = gm.wind + 0.015
      if gm.wind > gm.windTarget then gm.wind = gm.windTarget
    elseif gm.wind > gm.windTarget then
      gm.wind = gm.wind - 0.015
      if gm.wind < gm.windTarget then gm.wind = gm.windTarget
    end if
  end if

  ' Sleigh flight controls
  if key.ah(0) then sl.y = sl.y - 2.6
  if key.ah(1) then sl.y = sl.y + 2.6
  if key.ah(2) then sl.x = sl.x - 2.2
  if key.ah(3) then sl.x = sl.x + 2.2
  if sl.y < lay.fly_min then sl.y = lay.fly_min
  if sl.y > lay.fly_max then sl.y = lay.fly_max
  if sl.x < 18.0 then sl.x = 18.0
  if sl.x > lay.aw - SLEIGH_W - 110 then sl.x = lay.aw - SLEIGH_W - 110

  if key.drop then
    key.drop = FALSE
    gm.spawnGift()
  end if

  ' Scroll village objects & spawn new ones
  g_rx = -999.0
  for g_i = 0 to MAX_OBJ - 1
    if obj.on(g_i) then
      obj.x(g_i) = obj.x(g_i) - gm.cruise
      if obj.x(g_i) + obj.w(g_i) < -16.0 then
        obj.on(g_i) = FALSE
      else
        if obj.x(g_i) + obj.w(g_i) > g_rx then g_rx = obj.x(g_i) + obj.w(g_i)
        ' Smoking chimneys emit soot puffs
        if obj.chim(g_i) = CH_SMOKE then
          obj.sootCd(g_i) = obj.sootCd(g_i) - 1
          if obj.sootCd(g_i) <= 0 then
            obj.sootCd(g_i) = 42 + int(rnd * 32)
            if obj.x(g_i) > 20 and obj.x(g_i) < lay.aw - 20 then
              gm.spawnSoot(obj.x(g_i) + obj.chOffX(g_i) + 3, obj.y(g_i) - 16)
            end if
          end if
        end if
      end if
    end if
  next g_i

  g_gap = df.gapMin(gm.diff) + int(rnd * 36)
  if g_rx < lay.aw - g_gap then
    gm.spawnObject(lay.aw + 12.0)
  end if

  ' Sleigh forgiving hull hitbox
  g_hx0 = int(sl.x) + 10 : g_hy0 = int(sl.y) + 7
  g_hx1 = int(sl.x) + SLEIGH_W - 10 : g_hy1 = int(sl.y) + SLEIGH_H - 5

  ' Check hazards (tall pine & church steeple)
  for g_i = 0 to MAX_OBJ - 1
    if obj.on(g_i) then
      if obj.kind(g_i) = OBJ_PINE or obj.kind(g_i) = OBJ_STEEP then
        g_ox0 = int(obj.x(g_i)) + 9
        g_ox1 = int(obj.x(g_i)) + obj.w(g_i) - 9
        g_oy0 = obj.y(g_i) + 10
        g_oy1 = obj.y(g_i) + obj.h(g_i)
        if g_hx1 > g_ox0 and g_hx0 < g_ox1 and g_hy1 > g_oy0 and g_hy0 < g_oy1 then
          gm.hurtSleigh()
        end if
      end if
    end if
  next g_i

  ' Update falling gifts & check chimney deliveries
  g_pad = df.catchPad(gm.diff)
  for g_i = 0 to MAX_GIFT - 1
    if gf.on(g_i) then
      gf.vx(g_i) = gf.vx(g_i) + gm.wind * 0.055
      gf.vy(g_i) = gf.vy(g_i) + 0.14
      if gf.vy(g_i) > 6.2 then gf.vy(g_i) = 6.2
      gf.x(g_i) = gf.x(g_i) + gf.vx(g_i) - gm.cruise * 0.35
      gf.y(g_i) = gf.y(g_i) + gf.vy(g_i)

      ' Check collision against lit / golden chimneys
      g_cx = int(gf.x(g_i)) + GIFT_SZ \ 2
      g_cy = int(gf.y(g_i)) + GIFT_SZ
      for g_j = 0 to MAX_OBJ - 1
        if obj.on(g_j) then
          if obj.chim(g_j) = CH_LIT or obj.chim(g_j) = CH_GOLD then
            g_ox0 = int(obj.x(g_j)) + obj.chOffX(g_j) - g_pad
            g_ox1 = g_ox0 + CHIM_W + g_pad * 2
            g_oy0 = obj.y(g_j) - 14
            g_oy1 = obj.y(g_j) + 12
            if g_cx >= g_ox0 and g_cx <= g_ox1 and g_cy >= g_oy0 and g_cy <= g_oy1 then
              g_pts = 100
              if obj.chim(g_j) = CH_GOLD then g_pts = 250
              obj.chim(g_j) = CH_DONE
              gf.on(g_i) = FALSE
              gm.delivered = gm.delivered + 1
              gm.hits = gm.hits + 1
              gm.streak = gm.streak + 1
              if gm.streak > gm.bestStreak then gm.bestStreak = gm.streak
              g_mult = 1 + (gm.streak - 1) \ 3
              if g_mult > 5 then g_mult = 5
              gm.score = gm.score + g_pts * g_mult
              gm.spawnSpark(g_cx, g_oy0 + 4)
              if gm.delivered >= gm.target then gm.cleared = TRUE
              exit for
            end if
          end if
        end if
      next g_j

      ' Missed gift hits snow ground or leaves screen
      if gf.on(g_i) then
        if gf.y(g_i) + GIFT_SZ >= lay.gy or gf.x(g_i) < -20 or gf.x(g_i) > lay.aw + 20 then
          gf.on(g_i) = FALSE
          gm.misses = gm.misses + 1
          gm.streak = 0
          if gm.misses >= gm.maxMisses then
            gm.over = TRUE
            gm.overReason$ = "TOO MANY MISSED GIFTS"
          end if
        end if
      end if
    end if
  next g_i

  ' Update rising soot puffs
  for g_i = 0 to MAX_SOOT - 1
    if st.on(g_i) then
      st.age(g_i) = st.age(g_i) + 1
      st.x(g_i) = st.x(g_i) - gm.cruise * 0.65 + gm.wind * 1.15
      st.y(g_i) = st.y(g_i) - 1.15
      if st.y(g_i) < -16 or st.age(g_i) > 130 then
        st.on(g_i) = FALSE
      else
        g_ox0 = int(st.x(g_i)) + 2 : g_oy0 = int(st.y(g_i)) + 2
        if g_hx1 > g_ox0 and g_hx0 < g_ox0 + SOOT_SZ - 4 and g_hy1 > g_oy0 and g_hy0 < g_oy0 + SOOT_SZ - 4 then
          st.on(g_i) = FALSE
          gm.hurtSleigh()
        end if
      end if
    end if
  next g_i

  ' Update milk & cookies pickups
  gm.nextPickCd = gm.nextPickCd - 1
  if gm.nextPickCd <= 0 then
    gm.nextPickCd = 240 + int(rnd * 180)
    gm.spawnPickup()
  end if
  for g_i = 0 to MAX_PICK - 1
    if pk.on(g_i) then
      pk.phase(g_i) = pk.phase(g_i) + 1
      pk.x(g_i) = pk.x(g_i) - gm.cruise * 0.8
      pk.y(g_i) = pk.by(g_i) + sin(pk.phase(g_i) * 0.12) * 8.0
      if pk.x(g_i) < -20 then
        pk.on(g_i) = FALSE
      else
        g_ox0 = int(pk.x(g_i)) : g_oy0 = int(pk.y(g_i))
        if g_hx1 > g_ox0 and g_hx0 < g_ox0 + COOK_SZ and g_hy1 > g_oy0 and g_hy0 < g_oy0 + COOK_SZ then
          pk.on(g_i) = FALSE
          if gm.bells < gm.maxBells then
            gm.bells = gm.bells + 1
            gm.bellsDirty = TRUE
          else
            gm.score = gm.score + 150
          end if
          gm.spawnSpark(g_ox0 + 8, g_oy0 + 8)
        end if
      end if
    end if
  next g_i

  ' Update sparkles
  for g_i = 0 to MAX_SPARK - 1
    if sp.on(g_i) then
      sp.age(g_i) = sp.age(g_i) + 1
      if sp.age(g_i) >= 12 then sp.on(g_i) = FALSE
    end if
  next g_i

  ' Update parallax snowflakes (drifting visibly with wind!)
  for g_i = 0 to MAX_SNOW - 1
    sn.x(g_i) = sn.x(g_i) + gm.wind * 1.9 - gm.cruise * 0.25
    sn.y(g_i) = sn.y(g_i) + sn.vy(g_i)
    if sn.y(g_i) >= lay.gy - 4 then
      sn.y(g_i) = 2.0
      sn.x(g_i) = rnd * lay.aw
    end if
    if sn.x(g_i) < 0 then sn.x(g_i) = sn.x(g_i) + lay.aw
    if sn.x(g_i) >= lay.aw then sn.x(g_i) = sn.x(g_i) - lay.aw
  next g_i
end sub

sub gm.onTick()
  if gm.drawing or gm.inDlg or gm.over or gm.cleared then exit sub
  key.poll()
  g_now = timer
  g_steps = 0
  do while g_now >= gm.due and g_steps < 3
    gm.due = gm.due + STEP_MS
    gm.stepOnce()
    g_steps = g_steps + 1
    if gm.over or gm.cleared then exit do
  loop
  if g_now > gm.due + STEP_MS * 4 then gm.due = g_now + STEP_MS
  if g_steps > 0 then gm.frameDirty = TRUE
end sub

function gm.windState()
  if gm.wind <= -0.45 then
    gm.windState = 0
  elseif gm.wind <= -0.12 then
    gm.windState = 1
  elseif gm.wind < 0.12 then
    gm.windState = 2
  elseif gm.wind < 0.45 then
    gm.windState = 3
  else
    gm.windState = 4
  end if
end function

sub gm.drawBells()
  local i, bx
  scr.copyA(10, 8, gm.maxBells * 16 + 4, 16, PG_GAME)
  for i = 0 to gm.maxBells - 1
    bx = 12 + i * 16
    if i < gm.bells then
      ui.spr(SH_BELL_X, SH_BELL_Y, BELL_SZ, BELL_SZ, bx, 10)
    else
      ui.spr(SH_BELL_X + BELL_SZ, SH_BELL_Y, BELL_SZ, BELL_SZ, bx, 10)
    end if
  next i
  scr.markA(10, 8, gm.maxBells * 16 + 4, 16)
  gm.bellsDirty = FALSE
end sub

sub gm.drawVillage()
  g_ws = gm.windState()
  for g_i = 0 to MAX_OBJ - 1
    if obj.on(g_i) then
      g_x = int(obj.x(g_i))
      g_y = obj.y(g_i)
      select case obj.kind(g_i)
        case OBJ_CH0
          ui.spr(SH_HOUSE0_X, SH_HOUSE0_Y, H0_W, H0_H, g_x, g_y)
        case OBJ_CH1
          ui.spr(SH_HOUSE1_X, SH_HOUSE1_Y, H1_W, H1_H, g_x, g_y)
        case OBJ_CH2
          ui.spr(SH_HOUSE2_X, SH_HOUSE2_Y, H2_W, H2_H, g_x, g_y)
        case OBJ_PINE
          ui.spr(SH_PINE_X, SH_PINE_Y, HP_W, HP_H, g_x, g_y)
        case OBJ_STEEP
          ui.spr(SH_STEEP_X, SH_STEEP_Y, HS_W, HS_H, g_x, g_y)
      end select
      if obj.chim(g_i) >= 0 then
        ui.spr(SH_CHIM_X + obj.chim(g_i) * CHIM_W, SH_CHIM_Y, CHIM_W, CHIM_H, g_x + obj.chOffX(g_i), g_y - 12)
      end if
      if obj.sock(g_i) then
        ui.spr(SH_SOCK_X + g_ws * SOCK_W, SH_SOCK_Y, SOCK_W, SOCK_H, g_x + 8, g_y - 14)
      end if
    end if
  next g_i
end sub

sub gm.drawAllInitial()
  gm.drawVillage()
  ui.spr(SH_SLEIGH_X, SH_SLEIGH_Y, SLEIGH_W, SLEIGH_H, int(sl.x), int(sl.y))
  gm.drawBells()
end sub

sub gm.drawFrame()
  gm.drawing = TRUE
  page write PG_BACK

  ' 1. Restore old sky dirty rects from PG_GAME
  scr.copyA(sl.ox, sl.oy, SLEIGH_W, SLEIGH_H, PG_GAME)
  scr.markA(sl.ox, sl.oy, SLEIGH_W, SLEIGH_H)

  for g_i = 0 to MAX_GIFT - 1
    if gf.wasOn(g_i) then
      if gf.oy(g_i) < lay.vill_y then
        scr.copyA(gf.ox(g_i), gf.oy(g_i), GIFT_SZ, GIFT_SZ, PG_GAME)
        scr.markA(gf.ox(g_i), gf.oy(g_i), GIFT_SZ, GIFT_SZ)
      end if
    end if
  next g_i

  for g_i = 0 to MAX_SOOT - 1
    if st.wasOn(g_i) then
      if st.oy(g_i) < lay.vill_y then
        scr.copyA(st.ox(g_i), st.oy(g_i), SOOT_SZ, SOOT_SZ, PG_GAME)
        scr.markA(st.ox(g_i), st.oy(g_i), SOOT_SZ, SOOT_SZ)
      end if
    end if
  next g_i

  for g_i = 0 to MAX_PICK - 1
    if pk.wasOn(g_i) then
      scr.copyA(pk.ox(g_i), pk.oy(g_i), COOK_SZ, COOK_SZ, PG_GAME)
      scr.markA(pk.ox(g_i), pk.oy(g_i), COOK_SZ, COOK_SZ)
    end if
  next g_i

  for g_i = 0 to MAX_SPARK - 1
    if sp.wasOn(g_i) then
      if sp.y(g_i) < lay.vill_y then
        scr.copyA(sp.x(g_i), sp.y(g_i), SPARK_SZ, SPARK_SZ, PG_GAME)
        scr.markA(sp.x(g_i), sp.y(g_i), SPARK_SZ, SPARK_SZ)
      end if
    end if
  next g_i

  for g_i = 0 to MAX_SNOW - 1
    if sn.oy(g_i) < lay.vill_y then
      scr.copyA(sn.ox(g_i), sn.oy(g_i), 4, 4, PG_GAME)
      scr.markA(sn.ox(g_i), sn.oy(g_i), 4, 4)
    end if
  next g_i

  ' 2. Restore scrolling village band in one clean strip
  scr.copyA(0, lay.vill_y, lay.aw, lay.ah - lay.vill_y, PG_GAME)
  scr.markA(0, lay.vill_y, lay.aw, lay.ah - lay.vill_y)

  ' 3. Draw snowflakes
  for g_i = 0 to MAX_SNOW - 1
    g_x = int(sn.x(g_i)) : g_y = int(sn.y(g_i))
    if sn.sz(g_i) then
      ui.spr(SH_SNOW_X + 4, SH_SNOW_Y, 3, 3, g_x, g_y)
    else
      ui.spr(SH_SNOW_X, SH_SNOW_Y, 2, 2, g_x, g_y)
    end if
    if g_y < lay.vill_y then scr.markA(g_x, g_y, 4, 4)
    sn.ox(g_i) = g_x : sn.oy(g_i) = g_y
  next g_i

  ' 4. Draw village chalets, chimneys, windsocks & hazards
  gm.drawVillage()

  ' 5. Draw rising soot puffs
  for g_i = 0 to MAX_SOOT - 1
    if st.on(g_i) then
      g_x = int(st.x(g_i)) : g_y = int(st.y(g_i))
      ui.spr(SH_SOOT_X + ((st.age(g_i) \ 6) mod 2) * SOOT_SZ, SH_SOOT_Y, SOOT_SZ, SOOT_SZ, g_x, g_y)
      if g_y < lay.vill_y then scr.markA(g_x, g_y, SOOT_SZ, SOOT_SZ)
      st.ox(g_i) = g_x : st.oy(g_i) = g_y
      st.wasOn(g_i) = TRUE
    else
      st.wasOn(g_i) = FALSE
    end if
  next g_i

  ' 6. Draw floating milk & cookies pickups
  for g_i = 0 to MAX_PICK - 1
    if pk.on(g_i) then
      g_x = int(pk.x(g_i)) : g_y = int(pk.y(g_i))
      ui.spr(SH_COOK_X, SH_COOK_Y, COOK_SZ, COOK_SZ, g_x, g_y)
      scr.markA(g_x, g_y, COOK_SZ, COOK_SZ)
      pk.ox(g_i) = g_x : pk.oy(g_i) = g_y
      pk.wasOn(g_i) = TRUE
    else
      pk.wasOn(g_i) = FALSE
    end if
  next g_i

  ' 7. Draw falling gifts
  for g_i = 0 to MAX_GIFT - 1
    if gf.on(g_i) then
      g_x = int(gf.x(g_i)) : g_y = int(gf.y(g_i))
      ui.spr(SH_GIFT_X + gf.st(g_i) * GIFT_SZ, SH_GIFT_Y, GIFT_SZ, GIFT_SZ, g_x, g_y)
      if g_y < lay.vill_y then scr.markA(g_x, g_y, GIFT_SZ, GIFT_SZ)
      gf.ox(g_i) = g_x : gf.oy(g_i) = g_y
      gf.wasOn(g_i) = TRUE
    else
      gf.wasOn(g_i) = FALSE
    end if
  next g_i

  ' 8. Draw Santa's Sleigh (blinks during brief invulnerability)
  g_sx = int(sl.x) : g_sy = int(sl.y)
  if gm.invuln = 0 or ((gm.invuln \ 4) mod 2) = 0 then
    ui.spr(SH_SLEIGH_X + sl.frame * (SLEIGH_W + 2), SH_SLEIGH_Y, SLEIGH_W, SLEIGH_H, g_sx, g_sy)
  end if
  scr.markA(g_sx, g_sy, SLEIGH_W, SLEIGH_H)
  sl.ox = g_sx : sl.oy = g_sy

  ' 9. Draw delivery sparkles
  for g_i = 0 to MAX_SPARK - 1
    if sp.on(g_i) then
      ui.spr(SH_SPARK_X + min(2, sp.age(g_i) \ 4) * SPARK_SZ, SH_SPARK_Y, SPARK_SZ, SPARK_SZ, sp.x(g_i), sp.y(g_i))
      if sp.y(g_i) < lay.vill_y then scr.markA(sp.x(g_i), sp.y(g_i), SPARK_SZ, SPARK_SZ)
      sp.wasOn(g_i) = TRUE
    else
      sp.wasOn(g_i) = FALSE
    end if
  next g_i

  ' 10. Draw top-left sleigh bells cleanly above drifting snow
  gm.drawBells()

  scr.flush()
  gm.frameDirty = FALSE
  gm.drawing = FALSE
end sub

sub gm.redrawScene()
  page copy PG_GAME to PG_BACK
  page write PG_BACK
  gm.bellsDirty = TRUE
  gm.drawFrame()
  scr.present()
end sub

sub game.run(diff)
  local acc, nm$, hpos
  gm.diff = diff
  gm.town = 1
  gm.score = 0
  gm.maxBells = df.bells0(diff)
  gm.bells = gm.maxBells
  gm.maxMisses = df.maxMiss(diff)
  gm.hits = 0 : gm.drops = 0 : gm.misses = 0
  gm.streak = 0 : gm.bestStreak = 0
  gm.invuln = 0
  gm.over = FALSE : gm.cleared = FALSE : gm.wantQuit = FALSE
  gm.inDlg = FALSE : gm.drawing = FALSE : gm.frameDirty = FALSE
  gm.tickCount = 0

  gm.setupTown()
  gm.handlersOn()

  do
    if key.pause then
      key.pause = FALSE
      gm.inDlg = TRUE
      gm.handlersOff()
      if dlg.pause() then
        gm.wantQuit = TRUE
        exit do
      end if
      gm.inDlg = FALSE
      gm.redrawScene()
      gm.handlersOn()
    end if

    if gm.cleared then
      gm.inDlg = TRUE
      gm.handlersOff()
      acc = 0
      if gm.drops > 0 then acc = (gm.hits * 100) \ gm.drops
      dlg.townClear(gm.town, gm.score, acc, gm.bestStreak)
      gm.town = gm.town + 1
      gm.misses = 0
      gm.inDlg = FALSE
      gm.setupTown()
      gm.handlersOn()
    end if

    if gm.over then
      gm.inDlg = TRUE
      gm.handlersOff()
      acc = 0
      if gm.drops > 0 then acc = (gm.hits * 100) \ gm.drops
      dlg.gameOver(gm.overReason$, gm.town, gm.score, acc, gm.bestStreak)
      if hs.qualifies(gm.diff, gm.score) then
        nm$ = dlg.nameEntry$(gm.diff, gm.score)
        hpos = hs.insert(gm.diff, nm$, gm.town, gm.score)
        hs.save()
        dlg.scores(gm.diff, hpos)
      end if
      exit do
    end if

    if gm.frameDirty then gm.drawFrame()
    pause 4
  loop

  gm.handlersOff()
end sub
