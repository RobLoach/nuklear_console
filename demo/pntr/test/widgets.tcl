# A couple of widgets, changed with the keyboard and a gamepad.
size 480 300
frame 2

# Check a checkbox, then move down to the next one.
navigate "Widget Gallery/Basics/Checkboxes"
frame
assert {[page] eq "Checkboxes"}
assert {[focus] eq "Checkbox"}
key enter
key down
assert {[focus] eq "Right aligned"}
frame
assert image expected/checkboxes.png 0 diff/checkboxes.png

# Move a slider up a step, then go back.
navigate "Widget Gallery/Values/Sliders"
frame
assert {[focus] eq "Slider Float"}
gamepad right
frame
assert image expected/sliders.png 0 diff/sliders.png
gamepad b
frame
assert {[page] eq "Values"}
