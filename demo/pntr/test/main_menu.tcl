# The main menu, moving through it with the keyboard and a gamepad.
#
# A frame runs before each image check, as nuklear draws a frame before seeing the input in it.
size 480 300
frame 2
assert {[page] eq ""}
assert {[focus] eq "New Game"}
assert image test/expected/main_menu.png 0 test/diff/main_menu.png

key down
assert {[focus] eq "Options"}
gamepad down
assert {[focus] eq "Widget Gallery"}
frame
assert image test/expected/main_menu_gallery.png 0 test/diff/main_menu_gallery.png

# Up goes back past them.
key up
key up
assert {[focus] eq "New Game"}
