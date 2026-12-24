# Krimble RC-1 phone feedback — 2026-12-24

Baseline: RC-1, Android build 107, source 8e389290242a3e2f811e6d208d9551129a506cb6. George installed the APK on his Galaxy A26, confirmed the unwanted workspace border was gone, and scaled an image to 8,100 × 12,000 without a crash. The resize appeared stretched; no Image Size changes are included in this corrective pass.

George explicitly authorized three corrections: restore sizing for color wells, fix menu clipping, and increase Upscaler capacity.

## Toolbox color wells

The Android-only fit helper clamped every layout to 28 logical pixels. Restore adaptive sizing up to the historical 72-pixel maximum in a vertical toolbox with two or more whole columns, using the lesser of the actual allocation and configured column width. Preserve existing theme margins, single-column cap and horizontal sizing. Update enclosing layout before floating-height calculations and orientation changes to avoid the earlier startup and floating-toolbox regressions.

Verification: eight constexpr cases cross-checked; 1,257,296 independent arithmetic-model combinations checked fit, caps, and monotonicity. Android build and visual checks pending.

## Menus

Qt's native QMenu popup caps menu width to the available screen, while its action layout retains full-width columns; Krimble's show handler previously repositioned the narrowed popup without restoring its width. Restore the menu's natural width on show, retaining row height and existing positioning. Remove the width-only rejection of separator-aligned breaks while keeping the existing extra-column-count guard and Filter menu exception. No single-column/vertical-scroll conversion, no new menu gestures or changes to item order, and no artwork changes. Existing columns are allowed to extend outward; the physical screen may mask content truly outside the display.

Verification: source review against Qt popup/layout logic; Android portrait and landscape device verification pending.

## Upscaler

Raise the finite limit from 100 to 150 megapixels and use overflow-safe dimension checks and preview arithmetic. The reported 4,396 × 5,724 image at 2× produces 8,792 × 11,448 (100,650,816 pixels), which is now accepted by the guard. Keep 2×, 3× and 4× choices, interpolation, optional sharpening and the one-dialog-per-image fix unchanged. There is still a bounded memory safeguard; successful validation does not guarantee the phone can process every multilayer image under the ceiling.

Verification: 13 guard/model boundary tests passed. Full Android compilation and on-device large image tests pending.

No new build started. No app version, signing, billing, or unrelated code changed.
