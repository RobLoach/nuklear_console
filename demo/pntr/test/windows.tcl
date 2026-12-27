# Windows: opening, switching between and closing them.
#
# A frame runs before each image check, as nuklear draws a frame before seeing the input in it.
size 480 360
frame 2
navigate "Widget Gallery/Layout/Windows"
frame
assert {[window] eq ""}
assert {[focus] eq "Open Window"}

# A new window takes the focus, and dims the title of the other.
key enter
frame
assert {[window] eq "Window"}
assert {[focus] eq "Submenu"}
assert image expected/windows.png 0 diff/windows.png

# Each window has its own menus.
key enter
assert {[page] eq "Submenu"}
gamepad b
assert {[page] eq ""}

# LB/RB and Ctrl+Tab switch between them, keeping what's focused in each.
key down
assert {[focus] eq "Show Message"}
gamepad rb
assert {[window] eq ""}
assert {[page] eq "Windows"}
key ctrl+tab
assert {[window] eq "Window"}
assert {[focus] eq "Show Message"}
key ctrl+shift+tab
assert {[window] eq ""}
gamepad lb
assert {[window] eq "Window"}

# B closes it, and goes back to where it was opened from.
gamepad b
frame
assert {[window] eq ""}
assert {[focus] eq "Open Window"}
assert image expected/windows_closed.png 0 diff/windows_closed.png
