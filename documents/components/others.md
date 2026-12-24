# The rest

From `commander-x16`, with small changes : `display`, `keyboard`, `hid`, `usb`, `storage`, `sound`, `network`, `common` and `control`. `source/runtime` is what stands in for the board on the PC, with SDL3.

- `source/c128/main.c` has the options and the main loop, `input.c` the special keys, joysticks and mouse, `menu.c` the menu, and `settings.c` what is kept.
- `control` answers `scripts/control.py`, by USB or by TCP.
- A new library file goes in both `source/components/CMakeLists.txt` and `source/runtime/CMakeLists.txt`.
