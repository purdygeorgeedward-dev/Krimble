# Claude handoff: Krimble Photo Editor Pro

1. **Questions are not instructions.** Answer questions without changing code, behavior, settings, assets, or build and release state unless the owner separately directs the change.

Snapshot: 18 December 2026

## Review source and scope
[Repository](https://github.com/purdygeorgeedward-dev/krimble). Android-focused Krita fork. Latest narrow review branch `fix/krimble-number-stepper` at `6e0973c8cb4f61c06286a5f75bb5813795f7abbe`. Separate branch `fix/krimble-menu-and-autosave` at `f1d2fbda159fe687f64155c07d47a81d25` covers menu names/save feedback; earlier layout work is also separate. Don't merge independent branches as a side effect of a build. Determine exact ancestry and CI version before treating any fix as included.

The independent layout review already assigns `.101`. The newer number-stepper tree is the `.102` candidate; see [its CI run](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/50302162617) and [its release notes](https://github.com/purdygeorgeedward-dev/Krimble/blob/0c419270d866e837b5554da73218707b63949edb/docs/releases/v1.0.102-beta.md). Do not assume that `.102` combines all review branches.

## Completed in review
- On Android numeric slider and stepper values are readouts, not editable text fields. Pressing arrows or adjusting a slider must not bring up selection/copy UI or a keyboard. Left inset added; desktop numeric entry unchanged. Rounded-rectangle corner radius gets a live shape swatch, including asymmetric corners. This is distinct from the Zoom overlay on the canvas; its relocation was discussed, not approved.
- Attach Panel returns standard floating panels to the right dock/tab stack, never to the left toolbox. Rectangle width/height/ratio changes no longer silently trigger shape locks on Android. If a document already has a lock turned on, respect the lock until the user turns it off.
- Lock Toolbox disables edge dragging at the start of the gesture, including native splitter and the wider handle. It is not a snapback animation. Restore resizing on unlock.
- The separate menu/save branch addresses the same command appearing as “Merge Down” and “Merge with layer below,” and removes the noisy routine autosave notice without disabling Krita autosave. Verify this branch separately; don't promise it in a narrower build.

## Experimental upscaling, not shipped
**Standalone 3× back-projection prototype**, C++17, tested on opaque RGB8. Adds four correction passes to a Lanczos3 estimate. In eight synthetic test cases, RGB PSNR improved in all eight (mean +0.39 dB), luma SSIM in seven; some edge alignments showed stronger ringing. Keep Lanczos/Auto as-is. Before any optional integration, validate alpha and non-RGB modes, limit halos and memory, and measure speed/memory on the Galaxy. Better content-aware fill and an Adobe Bridge-style workflow remain separate goals.

## Acceptance
Desktop/mobile-path checks covered the readout behavior and shape swatch, right docking, lock paths and toolbox handle. Verify on the Galaxy: tap each stepper arrow, drag the numeric slider, test a changing corner swatch, drag an unconstrained rectangle, attach a floating panel, and drag the toolbox edge both locked and unlocked. Don't report a phone pass from desktop Qt checks. Preserve George's existing layout and avoid spontaneous UI edits.

## 18 December 2026, 1:25 PM MST: Layers panel minimum layout (master)
On Android the Layers panel contents sit in a frameless no-scroll-bar frame (LayerBox.cpp, objectName krimbleLayersArea) so they keep their full minimum layout and run off the right edge as one piece when the panel is narrow; the bottom buttons stay one row (the reflow filter is off). George: "The pieces of the layers menu should never overlap." This conflicts with the Layers top-row change on the `.101` layout branch. Verify on the Galaxy: narrow the docked Layers panel and check nothing overlaps or regroups.

## 18 December 2026, 1:24 PM MST: Layers top-row labels (master)
On Android the Layers top-row select-all, reset and filter buttons are 14 px icons with "All", "Reset", "Filter" under them (LayerBox.cpp, lambda krimbleLabelButton), taken from the `.101` review build. George: "I had also asked for smaller icons on the top buttons and text labels." The `.101` top-row layout changes were not taken. Panel minimum content width is now 311. Verify on the Galaxy that the labels show whole.
Dec 18, 5:48 PM MST: icons raised to 22 px (George: "Those icons are too small. The previous icons were only a little too big."), minimum 312 wide.
