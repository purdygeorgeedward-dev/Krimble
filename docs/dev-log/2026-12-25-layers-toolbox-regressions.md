# December 25: Layers margins, toolbox columns and icon shadows

George reported the Layers contents had lost their margins, an unnecessary empty column in the toolbox, and that changing icon sizes did not resize the dock. He also specified that the tool-icon shadow offset should be a percentage of icon height.

## Corrections
- Android Layers: move the existing six-unit inset into fixed scroll-area viewport margins. The inner body remains clipped when the panel is narrowed, but the margins cannot scroll away with it. No new controls, sizes or artwork; desktop retains the existing layout inset.
- Toolbox: use the saved number of columns and current cell width for the vertical scroll area's preferred size. Remove the artificial 60-unit minimum from the preferred column width; reserve only actual chrome. Correct the dock's integer column-width calculation and initiate the resize before releasing temporary bounds, preserving later manual resizing. Menu checkmarks read actual grid geometry, falling back to the stored preference before layout.
- An actual cell-size change now signals the docker explicitly. The dock recomputes its width using the stored column count after layout, and checks it again once Qt's geometry settles. Changing icon size is not treated as dragging a separator.
- Generic reverse icon shadows and the Cat Grey chisel on toolbox icons scale at 6.25% of physical icon height (one logical pixel at the original 16-unit size), rounded only to actual output pixels, minimum one pixel. Shared reverse-shadow cache distinguishes offsets. Existing icon assets, sparkle exclusion and non-toolbox chisel effects are unchanged.

## Checks
- Standalone C++17 syntax-only test compiled the exact constexpr geometry/shadow helpers, including their source assertions, with 356 grid cases (cell widths 12–100, columns 1–4) and physical shadow heights 1–256.
- Source inspection confirmed the Android Layers inset is outside the clipped body, the icon-size change signal reaches the docker, and the menu uses actual grid geometry. No app build was started.
- Before release, verify on the Galaxy A26 in portrait and landscape: dock/floating Layers panels in Mauve and Venus, narrow Layers preserving visible margins and clipping; toolbox columns 1–4 with icon sizes 16/18/20/24/32 and larger/smaller switches in both directions, menu checks and color wells, dragging and locking; compare shadow scaling at small/default/large sizes across standard and Cat Grey themes, preserving the wand sparkles. 
