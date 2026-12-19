' highscore.inc - top 10 per difficulty on C:/.santasleigh.

const HS_FILE$ = "C:/.santasleigh"
const HS_N = 10

dim string hs.n$(2, HS_N - 1) length 8
dim hs.s(2, HS_N - 1)
dim hs.lv(2, HS_N - 1)
dim hs.boot = FALSE

sub hs.defaults()
  local d, i
  for d = 0 to 2
    for i = 0 to HS_N - 1
      hs.n$(d, i) = "---"
      hs.lv(d, i) = 0
      hs.s(d, i) = 0
    next i
  next d
  ' Festive starter entries so the board looks lively on first launch
  hs.n$(0, 0) = "DASH"  : hs.lv(0, 0) = 4 : hs.s(0, 0) = 6500
  hs.n$(0, 1) = "VIXN"  : hs.lv(0, 1) = 3 : hs.s(0, 1) = 4200
  hs.n$(0, 2) = "COMT"  : hs.lv(0, 2) = 2 : hs.s(0, 2) = 2400
  hs.n$(1, 0) = "RUDY"  : hs.lv(1, 0) = 5 : hs.s(1, 0) = 9800
  hs.n$(1, 1) = "BLTZ"  : hs.lv(1, 1) = 3 : hs.s(1, 1) = 6100
  hs.n$(1, 2) = "CUPD"  : hs.lv(1, 2) = 2 : hs.s(1, 2) = 3500
  hs.n$(2, 0) = "NOEL"  : hs.lv(2, 0) = 5 : hs.s(2, 0) = 14500
  hs.n$(2, 1) = "KRIS"  : hs.lv(2, 1) = 4 : hs.s(2, 1) = 9200
  hs.n$(2, 2) = "ELF1"  : hs.lv(2, 2) = 2 : hs.s(2, 2) = 4800
end sub

sub hs.load()
  local d, i, ln$, p1, p2, p3, sc, lv, nm$
  hs.defaults()
  on error skip
  open HS_FILE$ for input as #1
  if mm.errno <> 0 then exit sub
  do while not eof(#1)
    line input #1, ln$
    p1 = instr(ln$, ",")
    if p1 > 1 then
      d = val(left$(ln$, p1 - 1))
      p2 = instr(p1 + 1, ln$, ",")
      p3 = instr(p2 + 1, ln$, ",")
      if d >= 0 and d <= 2 and p2 > p1 and p3 > p2 then
        nm$ = mid$(ln$, p1 + 1, p2 - p1 - 1)
        lv = val(mid$(ln$, p2 + 1, p3 - p2 - 1))
        sc = val(mid$(ln$, p3 + 1))
        if sc > 0 then hs.insert(d, nm$, lv, sc)
      end if
    end if
  loop
  close #1
end sub

sub hs.save()
  local d, i
  on error skip
  open HS_FILE$ for output as #1
  if mm.errno <> 0 then exit sub
  for d = 0 to 2
    for i = 0 to HS_N - 1
      if hs.s(d, i) > 0 then
        print #1, str$(d) + "," + hs.n$(d, i) + "," + str$(hs.lv(d, i)) + "," + str$(hs.s(d, i))
      end if
    next i
  next d
  close #1
end sub

function hs.qualifies(d, sc)
  if sc <= 0 then
    hs.qualifies = FALSE
    exit function
  end if
  hs.qualifies = (sc > hs.s(d, HS_N - 1))
end function

function hs.insert(d, nm$, lv, sc)
  local i, j, hpos
  hpos = -1
  for i = 0 to HS_N - 1
    if sc > hs.s(d, i) then
      hpos = i
      exit for
    end if
  next i
  if hpos < 0 then
    hs.insert = -1
    exit function
  end if
  for j = HS_N - 1 to hpos + 1 step -1
    hs.n$(d, j) = hs.n$(d, j - 1)
    hs.lv(d, j) = hs.lv(d, j - 1)
    hs.s(d, j) = hs.s(d, j - 1)
  next j
  if len(nm$) > 8 then nm$ = left$(nm$, 8)
  if nm$ = "" then nm$ = "SANTA"
  hs.n$(d, hpos) = ucase$(nm$)
  hs.lv(d, hpos) = lv
  hs.s(d, hpos) = sc
  hs.insert = hpos
end function
