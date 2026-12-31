# nuklear_console_demo

See [nuklear_console_demo.c](common/nuklear_console_demo.c) for an example of how to use nuklear_console.

![nuklear_console_demo Screenshot](common/nuklear_console_demo.gif)

## Tests

The [pntr demo](pntr) can run without a window, driven by [pntr/test/widgets.tcl](pntr/test/widgets.tcl), which changes a couple of widgets and compares them with the images in [pntr/test/expected](pntr/test/expected). The script is [Tcl](https://www.tcl-lang.org/), run by [pntr_app](https://github.com/RobLoach/pntr_app)'s TCL platform. [nuklear_console_tcl.h](../nuklear_console_tcl.h) adds a `console` command to check the focus and open menus, like `assert {[console focus] eq "Options"}`. Run a `frame` before checking an image, as Nuklear draws a frame before seeing the input in it.

``` bash
cd demo/pntr
cmake -B build-tcl -DRAYLIB=OFF -DTCL=ON
cmake --build build-tcl
ctest --test-dir build-tcl --output-on-failure
```

When an image doesn't match, `test/diff` shows what changed in magenta. After changing the demo on purpose, update the images with `--update`:

``` bash
./build-tcl/nuklear_console_demo_pntr_tcl --update --script=test/widgets.tcl
```
