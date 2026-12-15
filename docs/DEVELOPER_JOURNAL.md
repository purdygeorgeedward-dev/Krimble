# Krimble developer journal

## 2026-12-14 10:20 PM MST · Build 1.0.100

- 10:05 PM: pushed `961b1d17` "Build number 100" to master and fork-1.0.71; dispatched Android Build on master, label `1.0.100-beta` (run #113, 49468141935).
- 10:20 PM: success. APK artifact 16846242958, AAB artifact 16847225793.
- 10:21 PM: pushed `release-1.0.100` at `961b1d17`.
- 10:22 PM: pushed `8e0ef2b6` (release notes, build log row 100, release index, AGENTS.md, KRIMBLE_CHANGES.md) to master and fork-1.0.71.
- 10:23 PM: this journal entry and the handoff entry pushed to `docs/developer-handoff-2026-12-11`.

## 2026-12-13 11:36 PM MST · Build 1.0.99

- 11:20 PM: pushed `6bbfbf5b` "Build number 99" to master and fork-1.0.71; dispatched Android Build on master, label `1.0.99-beta` (run #112, 49226210199).
- 11:36 PM: success. APK artifact 16724600286, AAB artifact 16724241289.
- 11:38 PM: pushed `release-1.0.99` at `6bbfbf5b`; pushed `a5443527` (release notes, build log row 99, release index, AGENTS.md "Where we are") to master and fork-1.0.71.

## Darker Blue menu outlines

The Blue theme now uses `#1B2134` for menu and submenu outlines and the sides of the open menu title. The blue selection highlight, shadows, and other themes are unchanged. [Source change](https://github.com/purdygeorgeedward-dev/Krimble/commit/c05343ea963a971f6b97da41af24b9376b99e4cd). Verify the open title and submenu edges in the next Android build.

## Larger Brightness/Contrast buttons

Android’s compact Brightness/Contrast dialog now gives Reset, Cancel and OK at least 80 × 48 logical pixels, using the usual theme. Reset sits in the bottom row so Preview and Multiframe retain their room. [Source change](https://github.com/purdygeorgeedward-dev/Krimble/commit/66edfeb374044015017b2cadc63f2de9602c3928). The Qt form fit and all three buttons accepted clicks at 296, 339 and 640 logical pixels, with and without Multiframe; verify on the next Android build.

## Thinner Brightness/Contrast tracks

The Brightness and Contrast sliders now paint thinner tracks while keeping the same knob and touch geometry. Other sliders are unchanged. [Source change](https://github.com/purdygeorgeedward-dev/Krimble/commit/6fba1ac5e06582256c4a57ea194cabd05303c6a3). Qt checks covered both track styles; the Android build is still pending.

## QuickAdjust uses the standard dialog style

The Android title bar is black, the body follows the current theme, and the six adjustment rows no longer use individual outlines. Reset, Cancel and OK use the standard button row. Preview and Keep as layers sit together above it, with the same adjustment behavior. [Source change](https://github.com/purdygeorgeedward-dev/Krimble/commit/1a86717cb7bef55d909a981f4111511955c49e82). The Qt layout reproduction verified the black title, usable slider widths, and button signals at 296, 339 and 640 logical pixels. Retest the actual Android dialog in the next build.

## New Document button spacing

On Android, the Cancel and Create buttons now have 8 logical pixels of padding below them, without reducing their tap targets or changing their spacing. [Source change](https://github.com/purdygeorgeedward-dev/Krimble/commit/e40e26c98d4ed38a2e92456596b682aa54ede95d). A Qt layout reproduction passed at three narrow and wide sizes; verify on the phone after the next build.

## 2026-12-13 · Start Android in Basic brush smoothing

Owner’s K98 phone test restored a fluid stroke immediately with Basic smoothing. Full Android starts now reset only the smoothing mode to Basic before tools initialize. Other modes can still be selected during the session; the desktop preference is unchanged. [Source commit](https://github.com/purdygeorgeedward-dev/Krimble/commit/9fe39833f18f55a382c1a0569ef4ca259ecc77ba). A focused C++ test passed for both Android and desktop startup policy; the full Android app has not been rebuilt or tested for this change.

## 2026-12-13 · Enable Google Play distribution to Android phones

Commit [`d2dea67`](https://github.com/purdygeorgeedward-dev/Krimble/commit/d2dea673964f550fd7f451529deed4dbff77cade) changes only the Android manifest’s `supports-screens` declaration: small and normal screens are now enabled, alongside the unchanged large and extra-large support. The manifest was reread from `master` after the push. Run #111’s existing 1.0.98-beta AAB predates the fix. That bundle and its APK passed signature and 16 KB alignment preflight, but this change needs a fresh signed bundle and a handset eligibility check in Play Console. No Play upload or device test was performed.

## 2026-12-11 · Build 96 candidate

Krimble is the first development and release priority. This journal records source and test milestones; [the build log](../KRIMBLE_BUILD_LOG.md) is for successful builds, not candidates. See the [handoff](DEVELOPER_HANDOFF.md) for the current build and phone checks.

| Source milestone | Change | Evidence and limits |
| --- | --- | --- |
| `1855729` | Candidate includes continuous brush drags, visible Reset Brush restoring the shipped 40 px Basic-5 default, stroke previews instead of brush photos, and fixes for Save As resizing, Resize Canvas extension color and Recent Files overflow. | Targeted desktop Qt checks; no Android run confirmed. |
| `d0a39ae`, `45a31da` | Gradient Apply consumes pending points before scheduling paint, avoiding synchronous re-entry. Multi-point options fit mobile; conventional Add opens from the full button. | Isolated tests reproduced the old nested Apply and checked one operation for Path and Spread. Qt tested the Add menu at narrow widths. |
| `3e2a1bb` | Bundled Help covers the ten main menus, with 12 offline illustrations, black on white, Find/Go to, and a compact Close. | Compiled the Help dialog with the bundled resources and checked small portrait and landscape layouts. |
| `1aa5928` | Audited 283 Designer forms, fixed clipped labels and split-button affordances, reflowed selection controls, and added the multi-point gradient Help section. | Targeted Qt regression checks at 320, 360 and 412 px portrait widths and 740 px landscape. This was not a full Android or locale sweep. |

Mobile panel direction: tabs, not vertically stacked docks. The candidate tabs a reattached panel when it finds a visible dock on the same side. It does not migrate a saved stack; test upgrades separately from fresh installs. Do not treat the legacy `master` stacking path as the intended mobile layout.

## 2026-12-14: Default Mauve menu outline

[46c6148](https://github.com/purdygeorgeedward-dev/Krimble/commit/46c6148a804dd477ab7f94171e138068dc9358ed) moves the approved `#1B2134` outline from the separate Blue theme to the default Mauve theme (saved ID `Blue-Gray`). The same edge color feeds the menu, submenu, and open-title sides. Selection and shadow styling were not changed. Verified source readback on master; no Android build or device test yet.

## 2026-12-14: Extend dark menu outlines to the color themes

[7e77611](https://github.com/purdygeorgeedward-dev/Krimble/commit/7e776110a7e591516c24a4bba448ed56b3077e0d) supersedes the Mauve-only change. Keep the approved edge on Mauve and Blue, retain already-dark edges on the light menus, and derive a darker edge where needed. Black and White and selection/shadow styling are unchanged. Verified source readback on master; Android build and phone check pending.

## Android panel tabs and drag docking

[a6a6634](https://github.com/purdygeorgeedward-dev/Krimble/commit/a6a6634d94a4841c79bd225a5243d800481c4a97). The Android title bar and dock share the drag-release handler so dropping onto a panel or tab group can tabify. Existing menu docking was not changed. Selected tabs match the window fill; the strip is lighter, highlights are thinner, and the selected tab meets the panel without a line. Tested the tab rendering in a Qt widget harness at 339 and 720 logical pixels; Android build and drag gesture remain unverified.
