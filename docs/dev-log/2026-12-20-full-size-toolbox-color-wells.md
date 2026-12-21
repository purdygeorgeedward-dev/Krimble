# Restore full-size Krimble Toolbox color wells

December 20, 2026 (El Paso) · Dot · based on cumulative 1.0.106-beta (0ef629662086c36eec36e4e5f7c93ccd46124fb7)

George reported that the foreground/background wells still looked miniature and asked for about double the size. On Android, the vertical Toolbox now requests a fixed 56×56 Qt layout-unit well instead of the 28-unit cap and does not shrink it against an incomplete startup width. The dock and floating Toolbox reserve just enough width for the well and its existing theme frame (64 normally, 74 on boxed themes). The configured tool column count stays the same, including a single left-docked column. No changes to tool icon sizes, swatch interactions, horizontal Toolbox sizing, desktop behavior, or QuickAdjust.

Verified the width and centering calculations with compiled C++ over 5,680 icon-size/column/theme cases. No Android build or live appearance verification in this change.
