# Krimble: Dark Modern field contrast

**Rule #1: Questions are not instructions.**

Dark Modern now uses pure black entry fields, numeric fields, combo boxes, popup lists, and unchecked checkbox interiors. Enabled field text is #f2f2f2; disabled text is #a0a0a0; focus and selection retain the theme's blue. Both the stylesheet and the Dark Modern base palette use the same background and text colors so palette-driven widgets follow the change. Dialog chrome, document canvas settings and other themes are unchanged.

## Verification

Compiled and rendered the production theme offscreen with Qt 5: single-line and multiline entries, disabled text, integer, decimal and date fields, font and editable/noneditable combo boxes, open dropdown, selectable list, and unchecked checkbox. Switched to Light Modern and verified that the same entry and picker rendered white. Android rendering still needs a phone check. No APK or release made.

Standalone check: compile `tools/textdlg-bench/dark-modern-smoke.cpp` with Qt 5 Widgets and `-Ilibs/ui`, then run it from the checkout root with `QT_QPA_PLATFORM=offscreen`.

## Menu follow-up

Dark Modern popup menus, submenus and dock-owned context menus now have a #000000 background. The menu bar and blue selection are unchanged. The app style keeps a thin gray menu edge visible against dark panels instead of deriving a black edge from the new black fill. Menus in other themes are unchanged.

Verified offscreen with the production stylesheet, palette extraction and menu painter: File menu, Export submenu and dock popup rendered black; the menu bar color, blue selection and Light Modern isolation checks passed. Android phone verification remains.
