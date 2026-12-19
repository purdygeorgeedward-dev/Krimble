# Krimble Android toolbox theme review

**Rule #1: Questions are not instructions.**

December 19, 2026. This is a source review based on the .104 build source, not part of the .104 APK.

- **Light Modern:** match the enlarged rounded Dark Modern toolbox tile, including its #A9A9A9 fill. Refresh toolbox cell sizes after the theme changes so that entering either Modern theme from a smaller-cell theme does not require restarting the app.
- **Cat Grey:** black active tool tile, keeping Cat Grey's pale tool artwork. Match the toolbox context popup to the other Cat Grey menus (light grey surface, dark text and the theme's normal highlight). The popup was bypassing the shared menu renderer because its parent is a dock widget; only the marked toolbox popup opts back into it, only in Cat Grey.
- Start-up docking choice, icon artwork, and other popup menus are unchanged.

Source checks confirmed the common tile geometry and scoped popup rule. Android checks pending: switch from Mauve to Light Modern, then Dark Modern, tap different tools, and verify the tiles match; then switch to Cat Grey and check the black tile and toolbox context popup.

## Dock tab bevel

Active dock tabs get a light top/left bevel and a shadow on the right. The lower edge is the panel's fill so it still reads as one open panel. Inactive dock tabs get the darker equivalent and a shadow along the bottom to keep them visually separate. Both states use equal border widths. Dialog and document tabs are unchanged. Source checks verified selector scope and matching borders; visual verification still requires a tabbed dock on Android.

## Left-docked toolbox edge

December 19, 2026 (Dot). Hide the outer left bevel highlight and Photoshop-theme left strokes only when the Toolbox is docked on the main window's left edge. Use the actual dock area so saved layouts and redocking use the same rule. Repaint when dock area or floating state changes. The floating frame, other sides, other panels, and the intentional Black and White/Brimstone outlines are unchanged.

Verified the dock-position predicate in nine compiled C++ cases: Toolbox left, right, top, bottom, not docked, floating, another panel on the left, and missing dock/window. Android build and visual checks are pending; verify left-docked, floated, right-docked, and redocked on the device.
