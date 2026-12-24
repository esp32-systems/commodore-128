# components/vdc : the 8568, for 80 columns

- `vdc.c` is the registers, 64K, and block copy and fill. With register 28's bit 4 off it has only 16K, which repeats, as programs look for that.
- `vdc_draw.c` works out a line. `VDCDrawLine` is for characters 8 wide that aren't scrolled across, which is nearly always. `VDCDrawPixels` is for the rest, and slower.

Found by comparing with `x128` :

- Horizontal scroll is 7 for none (a character's width less 1), and less is to the left.
- The cursor's last line isn't shown. If it ends before it begins, it goes round.
- The gap between narrow characters is reversed and underlined too.
- Register 22 is one less than the pixels shown, except when they are double width.
