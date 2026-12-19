' input.inc - ON KEY handler + KEYDOWN release polling for smooth in-game flight.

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

function key.isDrop(k$)
  key.isDrop = (k$ = chr$(K_SPACE) or key.isEnter(k$))
end function

dim key.ah(3)
dim key.pause, key.drop
dim integer key_i, key_j
dim string ko_k$ length 4
dim integer ko_d

sub key.onKey()
  do
    ko_k$ = inkey$
    if ko_k$ = "" then exit do
    ko_d = asc(ko_k$) - K_UP
    if ko_d >= 0 and ko_d <= 3 then
      if not key.ah(ko_d) then key.ah(ko_d) = TRUE
    elseif key.isPause(ko_k$) then
      key.pause = TRUE
    elseif key.isDrop(ko_k$) then
      key.drop = TRUE
    end if
  loop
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
    else
      if key.isDown(key_j) then key.ah(key_j) = TRUE
    end if
  next key_j
end sub

sub key.reset()
  local j
  key.drain()
  for j = 0 to 3
    key.ah(j) = key.isDown(j)
  next j
  key.pause = FALSE
  key.drop = FALSE
end sub
