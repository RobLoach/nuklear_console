# nuklear_console_demo

See [nuklear_console_demo.c](common/nuklear_console_demo.c) for an example of how to use nuklear_console.

![nuklear_console_demo Screenshot](common/nuklear_console_demo.gif)

## Tests

The [pntr demo](pntr) can run without a window, driven by the scripts in [pntr/test](pntr/test), which compare it with the images in [pntr/test/expected](pntr/test/expected). The scripts are [Tcl](https://www.tcl-lang.org/), run by [pntr_app](https://github.com/RobLoach/pntr_app)'s script platform, which adds `focus` and `page` to get the focused widget and open menu, and `navigate path` to open a menu, like `assert {[focus] eq "Options"}`.

``` bash
cd demo/pntr
cmake -B build-script -DRAYLIB=OFF -DSCRIPT=ON
cmake --build build-script
ctest --test-dir build-script --output-on-failure
```

When an image doesn't match, `test/diff` shows what changed in magenta. After changing the demo on purpose, update the images with `--update`:

``` bash
./build-script/nuklear_console_demo_pntr_script --update --script=test/options.tcl
```

