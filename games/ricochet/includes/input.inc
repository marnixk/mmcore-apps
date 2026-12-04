' input.inc - INKEY$ in menus; ON KEY + KEYDOWN during play (tronix-style).

sub key.drain()
  do while inkey$ <> ""
  loop
end sub

function key.isEnter(k$)
  key.isEnter = (k$ = chr$(K_ENTER) or k$ = chr$(K_LF))
end function

function key.isPause(k$)
  key.isPause = (k$ = chr$(K_ESC) or k$ = "p" or k$ = "P")
end function

function key.isQuit(k$)
  key.isQuit = (k$ = "q" or k$ = "Q")
end function

function key.isFire(k$)
  key.isFire = (k$ = chr$(K_SPACE) or key.isEnter(k$))
end function

const KQ_MAX = 4
dim key.ah(3)
dim key.q(KQ_MAX - 1), key.qn
dim key.held = -1, key.t0
dim key.pause, key.fire
dim integer key_i, key_j
dim string ko_k$ length 4
dim integer ko_d

sub key.onKey()
  do
    ko_k$ = inkey$
    if ko_k$ = "" then exit do
    ko_d = asc(ko_k$) - K_UP
    if ko_d >= 0 and ko_d <= 3 then
      if not (key.ah(ko_d) and key.isDown(ko_d)) then key.press(ko_d)
    elseif key.isPause(ko_k$) then
      key.pause = TRUE
    elseif key.isFire(ko_k$) then
      key.fire = TRUE
    end if
  loop
end sub

sub key.press(d)
  if key.qn < KQ_MAX then
    key.q(key.qn) = d
    key.qn = key.qn + 1
  end if
  key.ah(d) = TRUE
  key.held = d
  key.t0 = timer
end sub

function key.isDown(d)
  key.isDown = FALSE
  for key_i = 1 to keydown(0)
    if keydown(key_i) = K_UP + d then key.isDown = TRUE
  next key_i
end function

sub key.poll()
  for key_j = 0 to 3
    if key.ah(key_j) then
      if not key.isDown(key_j) then key.ah(key_j) = FALSE
    end if
  next key_j
  if key.held >= 0 then
    if not key.ah(key.held) then
      key.held = -1
      for key_j = 0 to 3
        if key.ah(key_j) then key.held = key_j
      next key_j
    end if
  end if
end sub

dim integer kp_i
function key.pop()
  key.pop = -1
  if key.qn = 0 then exit function
  key.pop = key.q(0)
  for kp_i = 1 to key.qn - 1
    key.q(kp_i - 1) = key.q(kp_i)
  next kp_i
  key.qn = key.qn - 1
end function

sub key.reset()
  local j
  key.drain()
  for j = 0 to 3
    key.ah(j) = key.isDown(j)
  next j
  key.qn = 0
  key.held = -1
  key.pause = FALSE
  key.fire = FALSE
end sub