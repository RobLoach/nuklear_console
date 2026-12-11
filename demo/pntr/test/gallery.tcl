# The Widget Gallery, opened by path, and a few of its pages.
#
# A frame runs before each image check, as nuklear draws a frame before seeing the input in it.
size 480 300
frame 2
navigate "Widget Gallery"
frame
assert {[page] eq "Widget Gallery"}
assert {[focus] eq "Basics"}
assert image test/expected/gallery.png 0 test/diff/gallery.png

key enter
frame
assert {[page] eq "Basics"}
assert image test/expected/gallery_basics.png 0 test/diff/gallery_basics.png

# Each page, opened by its path.
foreach {path page image} {
    "Widget Gallery/Layout/Rows" Rows gallery_rows
    "Widget Gallery/Values/Sliders" Sliders gallery_sliders
} {
    navigate $path
    frame
    assert {[page] eq $page}
    assert image test/expected/$image.png 0 test/diff/$image.png
}

# Rows give their focused child, moving across and between rows.
navigate "Widget Gallery/Layout/Rows"
frame
assert {[focus] eq "sqrt"}
key right
assert {[focus] eq "pi"}
key down
assert {[focus] eq "%"}
key left
assert {[focus] eq "()"}
