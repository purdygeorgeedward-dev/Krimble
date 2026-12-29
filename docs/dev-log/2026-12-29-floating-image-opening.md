# Floating image opening geometry — Dec 29, 2026

Owner report at 04:13 MST: newly opened images in floating mode expand to the available workspace edges instead of their image dimensions. Owner clarified "Opening" and approved the focused fix at 04:15 MST ("Fix it").

Base `ce8347fcf06114661c4cf49eb4579efe7989c729` is the RC7 documentation head; the APK/AAB built from `b404dc925b12fb1fd795c47c049fa2bead8652b6` match code 5050513. No other features, assets, layout styles, docking, file handling, or release settings changed.

Confirmed source cause: `KisMainWindow::showView` unconditionally defaulted the first MDI window to maximized and inherited a sibling's maximization. It also called `imageView->showMaximized()` for the first view regardless of tabbed/floating mode.

Fix: only tabbed openings follow existing maximized behavior. New floating windows open normal, with the existing frame and scrollbars; sizing uses the document's native physical pixels converted to logical widget coordinates, the actual chrome and configured canvas zoom margin. Large images shrink proportionally to the available viewport, small images do not expand. Keep the title/control minimum and clamp placement into the viewport. Temporarily suppress Qt's inherited maximization during new floating creation, then restore the prior option. Supplied subwindows/session restoration, manual resize/maximize, orientation mode switching, and tabbed mode are not resized by the new helper.

Checks:
- `g++ -std=c++17 -Wall -Wextra -Werror tools/ci/check-floating-image-geometry.cpp -o /tmp/krimble-floating-test && /tmp/krimble-floating-test`: 1,091 cases passed (small/large/extreme-aspect, portrait/landscape, high-density sizing, control minimums, invalid input).
- `python3 tools/ci/check-floating-image-opening.py`: 16 source-integration assertions passed.
- Need standard Android native compile/package and actual Galaxy device checks: first small image open in floating portrait and landscape, second floating document even after manually maximizing a sibling, oversized landscape/portrait source, tiny title/control minimum, manual resize/maximize, switch tabs and open, and restore session geometry. No APK/AAB built or Play submission in this source-only change.
