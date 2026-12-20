# Krimble: compact Android Text Tool

**Rule #1: Questions are not instructions.**

The Android narrow-dialog pass treated the formatting strip and footer as generic rows and stacked both vertically. The main Text tab scrolled the editor with the controls and used the app-wide wide arrow scrollbar.

- Keep Font, Size and Color side by side, with abbreviated display space for long font names. The full names still appear in the picker.
- Put B, I, U, S and Aa on one compact row. These and the Font favorite star have no outlines. Checked buttons use the active theme fill, and tooltips and accessibility names remain available.
- Keep Reset, Cancel and OK in one row. Reset uses a plain label in place of the missing rotation glyph.
- Give the editor a separate, expanding area and scroll the formatting controls and preview independently using a thin bar or a touch swipe. Landscape keeps both areas side by side.
- Leave text formatting, presets, case changes, favorites and footer actions intact.

## Verification

Compiled the production dialog with the existing bench's Qt 5/i18n shim. Passed offscreen geometry and interaction checks at 320×580, 360×680, 360×410, and 690×340 landscape. Verified field order, one-row formatting and footer, borderless toggle fill transition, 11-unit scrollbar, and independent editor position while scrolling. Visually inspected the short portrait rendering. Android keyboard, touch scroller and app theme integration still need a phone test; no APK built.

To repeat from the repository root with Qt 5 development files installed:

```sh
g++ -std=c++17 -fPIC -Itools/textdlg-bench -Iplugins/tools/svgtexttool \
    $(pkg-config --cflags Qt5Widgets) plugins/tools/svgtexttool/KrimbleTextDialog.cpp \
    tools/textdlg-bench/compact-smoke.cpp $(pkg-config --libs Qt5Widgets) -o /tmp/krimble-text-smoke
cd /tmp
QT_QPA_PLATFORM=offscreen ./krimble-text-smoke portrait 320 580
QT_QPA_PLATFORM=offscreen ./krimble-text-smoke portrait 360 680
QT_QPA_PLATFORM=offscreen ./krimble-text-smoke portrait 360 410
QT_QPA_PLATFORM=offscreen ./krimble-text-smoke landscape 690 340
```

## Label refinement

Removed the visible Alignment heading; the four alignment icons keep tooltips and screen-reader names. The spacing section now labels its fields Letter, Line, and Kerning, with the full names available to screen readers. Rechecked all four Qt bench layouts. No Android APK built.
