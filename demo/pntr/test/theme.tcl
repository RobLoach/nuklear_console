# The Theme option, picked with the mouse.
#
# A frame runs before each image check, as nuklear draws a frame before seeing the input in it.
size 480 400
frame 2
navigate Options
frame
click 418 68
assert {[focus] eq "Gameplay"}

# The language shows only its chosen item.
for {set i 0} {$i < 5} {incr i} {
    key down
}
assert {[focus] eq "English"}
key down
assert {[focus] eq "Dracula"}
key enter
frame
click 240 208

# The scrollbar takes a frame to hide again.
frame 2
assert {[page] eq "Options"}
assert {[focus] eq "Solarized Light"}
assert image expected/theme.png 0 diff/theme.png
