# December 18, 2026 — Android build and release reconciliation

This is a dated audit, not a claim that the prereleases were published. Times below are El Paso MST (UTC−07:00). The Android successful build, exact source commit, version label, downloadable CI output, GitHub prerelease, and phone validation are independent records.

## What each successful build contains

| Beta | Exact source and branch | CI finished (MST) | Build output |
|---|---|---|---|
| .99 | [`6bbfbf5b866f0eb162570dbd5c89b8b979718e19`](https://github.com/purdygeorgeedward-dev/Krimble/commit/6bbfbf5b866f0eb162570dbd5c89b8b979718e19); `master` at dispatch; now pinned by `release-1.0.99` | Dec 13, 11:36 p.m. | [CI run](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/49226210199) · [APK ZIP](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/49226210199/artifacts/16724600286) · [AAB ZIP](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/49226210199/artifacts/16724241289) |
| .100 | [`961b1d175021f18d2e92a97edd352ce4a0e96ce6`](https://github.com/purdygeorgeedward-dev/Krimble/commit/961b1d175021f18d2e92a97edd352ce4a0e96ce6); `master` at dispatch; now pinned by `release-1.0.100` | Dec 14, 10:20 p.m. | [CI run](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/49468141935) · [APK ZIP](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/49468141935/artifacts/16846242958) · [AAB ZIP](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/49468141935/artifacts/16847225793) |
| .102 | [`0c419270d866e837b5554da73218707b63949edb`](https://github.com/purdygeorgeedward-dev/Krimble/commit/0c419270d866e837b5554da73218707b63949edb); `release-1.0.102` | Dec 18, 6:32 a.m. | [CI run](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/50302162617) · [APK ZIP](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/50302162617/artifacts/17229873511) · [AAB ZIP](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/50302162617/artifacts/17230802062) |
| .101 | [`92ef99074468b4149918850e923c0c728be55abb`](https://github.com/purdygeorgeedward-dev/Krimble/commit/92ef99074468b4149918850e923c0c728be55abb); `master` at dispatch | Dec 18, 6:22 p.m. | [CI run](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/50422869072) · [APK ZIP](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/50422869072/artifacts/17283445907) · [AAB ZIP](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/50422869072/artifacts/17283143368) |

### .99 · Basic smoothing and Android dialog fit

Basic smoothing is selected on a full Android launch; switching smoothing during the session remains available. The APK manifest enables small and normal phone screens. New Document adds an 8 logical-pixel lower inset; QuickAdjust uses standard panels and retains preview and layer behavior. Brightness/Contrast thins painted tracks without changing their touch geometry, and the action row grows to at least 80 × 48 logical pixels. Blue menu edges use a darker outline. Qt layout checks existed for relevant dialogs; they don't certify all phone dimensions.

### .100 · Themes, splash and drag-to-tab docking

Integrates supplied regular and holiday splash art and the Krimble Photo Editor Pro name. Darker outlines were applied per current color theme, while Black and White retained its existing frame. Dragging detached Android panels by their title bars can reach tab docking again; menu-based docking remains unchanged. Tab surface and seam were simplified. The `KRIMBLE-STROKE` diagnostics still existed at this snapshot. Verify actual phone theme changes, submenu borders, and panel docking.

### .102 · Separate Android interaction review

Rooted after .100, this line implements numerical stepper values as read-only displays while retaining arrows and drags, adds a corner-radius indicator, routes ordinary Attach Panel to the right stack, requires explicit rectangle size/ratio locks, and stops a locked toolbox resizing at its edge. It does not merge the .101 master Layers-panel changes. The targeted Qt checks reported in the [review notes](17230802062) are separate from the signed CI. On a phone, verify arrows/drag don't summon a keyboard or text select popup, change both corner radii, attach right, draw a non-square rectangle with locks off, test explicit ratio/size locks, and test toolbox resize with lock off/on.

### .101 · Later CI, different source

This was dispatched on master later the same day. The .100-to-.101 code change is limited to the Android Layers panel and build version: keep the fixed minimum layout, let a narrow dock clip the right side, keep bottom actions on one row, add All/Reset/Filter labels, and enlarge the top icons to 22 px. The older .101 panel-layout review and .102 candidate are not the source. UI previews are not phone tests. See [the .101 release notes](../releases/v1.0.101-beta.md) for precise phone checks.

## Publication and existing artifacts

- .96, .97, and .98 were already posted as source-only prereleases, not missing releases. The matching run artifacts were still available at the audit: [CI run](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/48856340996) · [APK ZIP](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/48856340996/artifacts/16564606061) for .96, [CI run](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/48935951819) · [APK ZIP](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/48935951819/artifacts/16600212531) for .97, and [CI run](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/49187209300) · [APK ZIP](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/49187209300/artifacts/16707117810) · [AAB ZIP](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/49187209300/artifacts/16706818847) for .98.
- .99–.102 were successful but unposted when audited. Check [live GitHub Releases](https://github.com/purdygeorgeedward-dev/Krimble/releases) before claiming which entries and attached binaries are available.
- Both .101 and .102 jobs succeeded at installing the signing keystore and verifying/signing-naming the APK and AAB outputs. Use their exact artifact links, not filenames copied from another build. CI artifacts are retention-limited.
- Historical builds 45–54 shared the same 1.0.45-beta version label; don't synthesize new release tags for that gap. A failed or cancelled job is not a released build.

For future updates, record the exact build commit, dispatch and completion time, CI result, output links, device evidence, published tag and actual assets. If a branch moves after building, do not tag its new tip as the old build.

## December 18, 2026 (MST) · Release publication audit

Published .99, .100, .101 and .102 prerelease pages; their notes link the matching signed CI artifacts. Post-publication verification found the newly created tags point at the master documentation head, not their respective build commits. Use the immutable source commits and Actions runs above until tag repair. No release installers were attached.
