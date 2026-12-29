# Update the Rev C DWIN display

[English](REV_C_DISPLAY_EN.md) · [Español](GUIA_FINAL_REV_C.md)

The Rev C display has 8 MiB of flash. The verified layout uses library **24**
for backgrounds and **28** for mode icons. Loading libraries 32 and 40 can
overwrite the ASCII font.

1. Edit `DWprj.hmi` in DGUS and generate the files in `DWIN_SET`. Build
   `24_fondo.ICL` from pages 00–09 in order and `28_modos.ICL` with AUTO,
   HEAT, COOL, FAN and OFF in order. All images are 480 × 480.
2. Run `python3 pantalla_rev_c/preparar_sd.py` from the repository root.
   The script checks the ICL files, CFG and touch controls. It places the
   full-screen mode icon behind the numeric fields in the output.
3. Copy the printed `DWIN_SET` directory to the root of the microSD.
   Switch the display off to insert or remove the card. Let the download
   complete before switching it off again and removing the card.

Use `--solo-fondos` to package just the two ICL files. The normal package
keeps the existing font. For recovery from a local backup use
`--fuente path/to/0_DWIN_ASC.HZK`.

Keep one Variable Icon on page 00 at VP 1004 with library 28 and matching
value and icon ranges 0–4. Put the slideshow button on page 00 at VP 2000
with key 0031. Pages 02–09 use a full-screen key 0030 at VP 2000 for wake.
Page 02 is the idle page and 03–09 are slides. See the [firmware VP map](../firmware/thermostat_rev_b/DWIN_DGUS_REV_B_EN.md)
for date, time, temperature and button codes.

## Date and optional early-start dialog

Set page 02 to yyyy/MM/dd with three Data Variable Display controls, font 0
and zero decimals. Year (VP 100E) takes **four integer digits**, size 32 at
X 13, Y 54. Month (100D) and day (100C) take two digits each. Keep the two
slashes on the artwork. The SD packager normalizes the year control in the
output. Rebuild `24_fondo.ICL` after editing `02_fondo.png`.

For the optional confirmation dialog add page 10 to library 24. Slides
remain pages 03–09. Add buttons at VP 2000 using Return Key Code 0034
for confirm or 0035 for cancel, with auto-upload and local page switching
disabled. Load the screen project before compiling the NodeMCU with
`-DDWIN_FORCE_POPUP=1`. The web confirmation is available with the current
DWIN installation. The minimum protection delay remains five minutes.
