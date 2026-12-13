# Options: switching tabs, changing a setting, and going back.
#
# A frame runs before each image check, as nuklear draws a frame before seeing the input in it.
size 480 300
frame 2
key down
key enter
frame
assert {[page] eq "Options"}
assert {[focus] eq "Video"}
assert image test/expected/options_video.png 0 test/diff/options_video.png

# RB, or Shift+Down on a keyboard, switches tabs.
gamepad rb
assert {[focus] eq "Audio"}
key shift+down
assert {[focus] eq "Controls"}
gamepad lb
assert {[focus] eq "Audio"}
frame
assert image test/expected/options_audio.png 0 test/diff/options_audio.png

# Into the tab, and a slider down a step.
key down
assert {[focus] eq "Master Volume"}
key left
frame
assert image test/expected/options_volume.png 0 test/diff/options_volume.png

# B goes back to the main menu, onto Options.
gamepad b
frame
assert {[page] eq ""}
assert {[focus] eq "Options"}
