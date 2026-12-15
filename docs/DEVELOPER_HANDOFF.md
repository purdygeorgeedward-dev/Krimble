# Krimble developer handoff

## 2026-12-14 10:20 PM MST · Build 1.0.100 done (last build; next number 101)

[Android build #113](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/49468141935) from `master` at `961b1d17` succeeded (George, 10:02 PM: "Build it."). Includes the new splash images (`90b025d5`), README and the name Krimble Photo Editor Pro, darker menu outlines for Mauve (`46c6148a`) and all color themes (`7e776110`), and Android panel drag-to-tab docking with simpler tabs (`a6a6634d`). APK artifact 16846242958, AAB artifact 16847225793 (both expire Dec 28). Release target branch `release-1.0.100` pushed at `961b1d17`; tag `v1.0.100-beta`, title "Krimble v1.0.100-beta", notes `RELEASE_NOTES_1.0.100-beta.md` on master: tag and release are George's to make. `KRIMBLE-STROKE` log lines (`0ee72649`) still in the code, his call. `master` and `fork-1.0.71` equal at `8e0ef2b6`. Phone checks owed: menu outlines on Mauve and the other color themes, panel title-bar drag onto a docked panel and its tab row, tab colors and the selected-tab seam (see the two sections at the end of this file).

## 2026-12-13 11:36 PM MST · Build 1.0.99 done (last build; next number 100)

[Android build #112](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/49226210199) from `master` at `6bbfbf5b` succeeded (George, 11:16 PM: "Build it from current source."). Includes Basic smoothing at launch (`9fe39833`), the phone-screen Play fix (`d2dea673`), QuickAdjust and Brightness/Contrast dialog changes and the Blue menu outline. APK artifact 16724600286, AAB artifact 16724241289 (both expire Dec 28). Release target branch `release-1.0.99` pushed at `6bbfbf5b`; tag `v1.0.99-beta`, title "Krimble v1.0.99-beta", notes `RELEASE_NOTES_1.0.99-beta.md` on master: tag and release are George's to make. `KRIMBLE-STROKE` log lines (`0ee72649`) still in the code, his call. `master` and `fork-1.0.71` equal at `a5443527`. Phone checks owed: Basic smoothing after a full relaunch, Galaxy A26 eligibility in Play Console with this AAB, the dialogs listed in docs/releases/v1.0.99-beta.md.

## QuickAdjust uses the standard dialog style

The Android title bar is black, the body follows the current theme, and the six adjustment rows no longer use individual outlines. Reset, Cancel and OK use the standard button row. Preview and Keep as layers sit together above it, with the same adjustment behavior. [Source change](https://github.com/purdygeorgeedward-dev/Krimble/commit/1a86717cb7bef55d909a981f4111511955c49e82). The Qt layout reproduction verified the black title, usable slider widths, and button signals at 296, 339 and 640 logical pixels. Retest the actual Android dialog in the next build.

## 2026-12-13 · Next Android brush check

Build from the Basic smoothing commit or later. On Android, select a different smoothing mode, fully quit and relaunch Krimble, and confirm Brush → Tool Options shows Basic without changing your brush preset. Repeat a slow S-curve. Backgrounding and resuming is not a full launch. [Source commit](https://github.com/purdygeorgeedward-dev/Krimble/commit/9fe39833f18f55a382c1a0569ef4ca259ecc77ba). A focused C++ test passed for both Android and desktop startup policy; the full Android app has not been rebuilt or tested for this change.

## Next Android build: include the phone eligibility fix

Build from `master` at [`d2dea67`](https://github.com/purdygeorgeedward-dev/Krimble/commit/d2dea673964f550fd7f451529deed4dbff77cade) or later. Do not use the already-built 1.0.98-beta AAB from run #111 to verify phone eligibility: it still has `normalScreens=false` and `smallScreens=false`. Use the intended Gradle beta version and a version code not already consumed in Play. On the new bundle, check the merged manifest’s four screen flags and compare its signing certificate with Play Console’s upload certificate. In Play Console, confirm the Galaxy A26 is eligible for the internal-testing release before testing an install. The older instructions below are retained for the historical build, not the next Play test.

**Priority: Krimble before other projects.** Snapshot: 2026-12-11. These notes live on a docs-only branch to keep an in-flight Android build reproducible. See the [developer journal](DEVELOPER_JOURNAL.md) for changes and evidence.

## Build the exact candidate

- Target: [`fix/brush-drag-and-reset` at `1aa5928`](https://github.com/purdygeorgeedward-dev/Krimble/commit/1aa5928e9591f1a99f303e10360c897414422ace).
- In [Android Build](https://github.com/purdygeorgeedward-dev/Krimble/actions/workflows/android-build.yml), select that branch and enter `1.0.96-beta` for **beta**. Do not accept the visible 1.0.95 default: the version check compares this input with `packaging/android/apk/build.gradle`.
- No manual run for this SHA was found at this snapshot. Source is pushed; a passing Android build or APK is not implied. Do not build from the docs branch.
- Known published baseline: [1.0.95 beta](https://github.com/purdygeorgeedward-dev/Krimble/releases/tag/v1.0.95-beta). After a successful build, record run, exact SHA, and result in [the build log](../KRIMBLE_BUILD_LOG.md). Release metadata: target SHA, tag `v1.0.96-beta`, title **Krimble 1.0.96 Beta**, version **1.0.96-beta**, notes from the verified changes, marked **pre-release**. Confirm the artifact/version before attaching or publishing. No production rollout is implied.

## Phone acceptance order

1. On Galaxy A26 5G, first use a fresh install if you can do so without losing work. Also test an in-place upgrade with a saved panel layout. **Do not clear data without a backup.** Confirm Android rotation, opening a new image, and usable canvas.
2. Brushes: drag a continuous finger stroke, change size repeatedly, use visible Reset Brush, and confirm the restored stroke is not pencil-thin. Verify the Brushes panel shows useful sample strokes across several presets.
3. Gradient: test Apply for both Multi-point Path and Spread, undo the fill once, and verify Add in a conventional gradient mode opens its choices when tapped anywhere on the button.
4. Save As: resize vertically and check title/grips. Resize Canvas: set extension color, grow canvas, preserve original pixels and active layer, then undo. Confirm Recent Files wraps without a horizontal scrollbar.
5. Panels: detach and reattach near a visible dock to test tabs. Check old saved stacks separately; do not assume they migrate. Verify Help, its illustrations, Find, Close and visible button labels at ordinary and larger system text sizes.

## Source checks

From the candidate checkout, run `python3 tools/ci/check_build_number.py 1.0.96-beta`, `python3 tools/help/make_help.py --check`, and `tools/button-audit/run.sh` with Qt development dependencies. Update Help from the sources under `tools/help/` after menu changes. Link future journal entries to a commit and distinguish source, desktop checks, Android artifact, handset test, and published release.

## Next Android build: Menu outlines

Build from master at or after [7e77611](https://github.com/purdygeorgeedward-dev/Krimble/commit/7e776110a7e591516c24a4bba448ed56b3077e0d). Start on the default Mauve theme and open a menu and submenu. Check that their outlines and the open menu title edges are visibly darker than the menu fill. Repeat on the other color themes, including a light one, and confirm the selection highlight, shadows, and Black and White outlines are unchanged. K99 does not contain this fix.

## Android panel tabs and drag docking

[a6a6634](https://github.com/purdygeorgeedward-dev/Krimble/commit/a6a6634d94a4841c79bd225a5243d800481c4a97). On the next Android build, test a floating Layers or Tool Options panel: drag its title onto a docked panel, then repeat onto the tab row. Check it joins as a tab instead of stacking, and that menu docking still works. Compare selected and inactive tab fills and confirm there is no line across the selected tab's base. Test a float over the canvas stays floating.
