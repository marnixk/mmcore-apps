' music.inc - sound is OFF: the game is completely silent.
const MUSIC_ON = 0
const SFX_ON = 0

sub music.start()
  if MUSIC_ON = 0 then exit sub
end sub

sub music.stop()
  if MUSIC_ON = 0 then exit sub
  play stop
end sub