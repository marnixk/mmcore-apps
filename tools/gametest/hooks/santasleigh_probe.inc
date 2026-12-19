' santasleigh_probe.inc - deterministic layout, physics, delivery & hazard probe.

sub pb.assert(cond, msg$)
  if not cond then
    print #9, "?FAIL: " + msg$
  else
    print #9, "OK: " + msg$
  end if
end sub

sub pb.run()
  local i, steps, hitLit, hitGold, bellsBefore, bellsAfter
  local float xWindPos, xWindNeg

  open "C:/santasleighlog.txt" for output as #9
  print #9, "PROBE santasleigh res=" + lay.res$ + " aw=" + str$(lay.aw) + " ah=" + str$(lay.ah)

  ' 1. Layout zero-clipping bounds check
  pb.assert(lay.my >= 0 and lay.my + lay.mh <= lay.ah, "menu_bounds")
  pb.assert(lay.sy0 >= 0 and lay.sy0 + lay.sph <= lay.ah, "scores_panel_bounds")
  pb.assert(lay.sby >= lay.sy0 + lay.sph and lay.sby + 22 <= lay.ah, "scores_btn_bounds")
  pb.assert(lay.sx0 >= 0 and lay.sx0 + 3 * lay.spw + 2 * lay.sgap <= lay.aw, "scores_width_bounds")
  pb.assert(lay.fly_min >= 16 and lay.fly_max < lay.gy, "flight_corridor_bounds")

  ' 2. Wind drift & gravity check
  gm.diff = DF_MEDIUM : gm.town = 1 : gm.score = 0
  gm.maxBells = df.bells0(DF_MEDIUM) : gm.bells = gm.maxBells
  gm.maxMisses = 20 : gm.hits = 0 : gm.drops = 0 : gm.misses = 0
  gm.streak = 0 : gm.bestStreak = 0 : gm.invuln = 0
  gm.over = FALSE : gm.cleared = FALSE : gm.tickCount = 0
  gm.clearEntities()
  gm.cruise = 1.9 : gm.wind = 0.6 : gm.windTarget = 0.6 : gm.windTimer = 999
  sl.x = 120.0 : sl.y = lay.fly_min + 20.0 : gm.dropCd = 0
  gm.spawnGift()
  for steps = 1 to 16
    gm.stepOnce()
  next steps
  xWindPos = gf.x(0)

  gm.clearEntities()
  gm.wind = -0.6 : gm.windTarget = -0.6 : gm.windTimer = 999
  sl.x = 120.0 : sl.y = lay.fly_min + 20.0 : gm.dropCd = 0
  gm.spawnGift()
  for steps = 1 to 16
    gm.stepOnce()
  next steps
  xWindNeg = gf.x(0)
  pb.assert(xWindPos > xWindNeg + 3.0, "wind_drift_direction")
  pb.assert(gf.y(0) > lay.fly_min + 40.0, "gift_gravity_fall")

  ' 3. Lit & Golden chimney delivery + streak scoring
  gm.clearEntities()
  gm.score = 0 : gm.delivered = 0 : gm.hits = 0 : gm.streak = 0 : gm.bestStreak = 0 : gm.target = 10
  gm.wind = 0.0 : gm.windTarget = 0.0 : gm.cruise = 0.0
  obj.on(0) = TRUE : obj.kind(0) = OBJ_CH0 : obj.w(0) = H0_W : obj.h(0) = H0_H
  obj.x(0) = 100.0 : obj.y(0) = lay.gy - H0_H + 2 : obj.chOffX(0) = 44 : obj.chim(0) = CH_LIT : obj.sock(0) = FALSE
  sl.x = 128.0 : sl.y = obj.y(0) - 70.0 : gm.dropCd = 0
  gm.spawnGift()
  for steps = 1 to 40
    gm.stepOnce()
    if obj.chim(0) = CH_DONE then exit for
  next steps
  hitLit = (obj.chim(0) = CH_DONE and gm.score = 100 and gm.streak = 1)
  pb.assert(hitLit, "lit_chimney_delivery")

  obj.chim(0) = CH_GOLD
  gm.dropCd = 0
  gm.spawnGift()
  for steps = 1 to 40
    gm.stepOnce()
    if obj.chim(0) = CH_DONE then exit for
  next steps
  hitGold = (obj.chim(0) = CH_DONE and gm.score = 350 and gm.streak = 2)
  pb.assert(hitGold, "gold_chimney_bonus")

  ' 4. Hazard collision loses bell & sets invulnerability, cookies restore bell
  bellsBefore = gm.bells
  gm.invuln = 0
  gm.hurtSleigh()
  pb.assert(gm.bells = bellsBefore - 1 and gm.invuln > 0, "hazard_loses_bell")
  pk.on(0) = TRUE : pk.x(0) = sl.x + 24.0 : pk.by(0) = sl.y + 10.0 : pk.y(0) = sl.y + 10.0 : pk.phase(0) = 0
  gm.stepOnce()
  bellsAfter = gm.bells
  pb.assert(bellsAfter = bellsBefore, "cookies_restore_bell")

  ' 5. High score insert & sort
  i = hs.insert(DF_MEDIUM, "TESTER", 7, 99999)
  pb.assert(i = 0 and hs.s(DF_MEDIUM, 0) = 99999 and hs.n$(DF_MEDIUM, 0) = "TESTER", "highscore_insert")

  print #9, "PROBE_DONE"
  close #9
end sub
