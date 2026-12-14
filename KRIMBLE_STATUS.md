# Krimble Status Index

## OPEN ITEMS (current list; every session reads this first and updates it)
Started 2026-12-06 2:45 PM MST ("You are losing track of information... you aren't writing good handoff files or documentation.").
Rules: only .90 (fork-1.0.71). Never touch .87. Never drop an item yourself: ask him and show it with the Preview Tool
(the real-code harness, /mnt/project-files/krimble-preview/harness-src). Pictures: cropped tight, enlarged, light theme unless the
picture is about a dark theme. Keep his numbers. Pictures are in /mnt/project-files/krimble-preview/.

Wiped 2026-12-06 7:19 PM MST ("Fuck this. Wipe this list. Wipe all of it. This is all nonsense!!!!!!"). Empty. Add only items from his own words.

| Date (MST) | His words | State | Preview Tool picture |
|---|---|---|---|
| 2026-12-13 5:27 PM | "Brushes make dots. Brushes used to work fine." / "Ok. Fix it." | Open. Cause not found in the code; KRIMBLE-STROKE lines added to Show Krimble Log (pushed, not built). Read them after one finger stroke on build 98. Leading guess: finger pressure with Basic-5 Size Opacity (KRIMBLE_CHANGES.md Dec 13). | none (not a UI item) |
| 2026-12-06 8:52 PM | .90 list: 1. "The unselected tab needs a hilights line, but nowhere near as bright as the selected tab. The triangle button should match the scrollbar controls. The track area above and below horizontal scrollbar are too thick." (pictures in docs/krimble-refs: Screenshot_20261206_203714, _203423, Stupid1, _203021, _181734) | Fixed, not built: dim highlight on unselected dialog tabs; end buttons as in 5; thinner track band on horizontal bars (Preview Tool pt-tabs-highlight-track-mauve.png) | - |
| 2026-12-06 8:52 PM | .90 list: 2. "Toolbox needs a darker shadow line. Match the divider." (pictures in docs/krimble-refs: Screenshot_20261206_203714, _203423, Stupid1, _203021, _181734) | Fixed, not built: black line on the toolbox right edge, as the divider (Preview Tool pt-toolbox-right-edge-mauve.png) | - |
| 2026-12-06 8:52 PM | .90 list: 3. "Square buttons look awful. Go back to rounded. Also make the window area match the selected tab. Put hilight along top edge of area to match top of tab. Don't put it under the selected tab. Only the unselected tabs." (pictures in docs/krimble-refs: Screenshot_20261206_203714, _203423, Stupid1, _203021, _181734) | Fixed, not built: Save and Orientation rounded; page area in the selected tab's color, no gap; light line under unselected tabs only (Preview Tool pt-new-dialog-rounded-tabs-mauve.png) | - |
| 2026-12-06 8:52 PM | .90 list: 4. "Remove the line separating the menu title area from the menu." (pictures in docs/krimble-refs: Screenshot_20261206_203714, _203423, Stupid1, _203021, _181734) | Fixed (9:11 PM: "There should never be any separation between menu title area and menu area."): menu-bar menus have no top edge (KrimbleButtonStyle.h, KrimbleBevelsAndTabs.inc, KisWideDockSeparatorStyle.cpp) | pt-menu-no-top-line-mauve.png |
| 2026-12-06 8:52 PM | .90 list: 5. "Directional buttons need bevels and should match handle." (pictures in docs/krimble-refs: Screenshot_20261206_203714, _203423, Stupid1, _203021, _181734) | Fixed, not built: end buttons in the handle's color with its bevel (Preview Tool pt-scroll-buttons-match-handle-mauve.png) | - |
| 2026-12-06 8:52 PM | .90 list: 6. "The scrollbars sometimes have too much space on the track to move a very small distance. I think that happened because I changed the rule for their length. Restore previous way." (pictures in docs/krimble-refs: Screenshot_20261206_203714, _203423, Stupid1, _203021, _181734) | Fixed, not built: handle length follows how much shows again (Preview Tool pt-scrollbar-proportional-mauve.png) | - |
| 2026-12-06 8:07 PM | A. "Docking at top creates weird anomalous horizontal line. Also, I didn't want to dock at the top in the first place." (.89, screenshot Screenshot_20261206_195632) | Fixed on .90 (KoToolBoxDocker.cpp): the grip divider was drawn at "the bottom of the grip", which is mid-height when the grip stands on the left (docked top); no divider then. No docking at the top any more; pushed up, it stops under the menu bar. Not built yet | - |
| 2026-12-06 8:07 PM | B. "Docking left forced the toolbox below the image window title instead of the menu bar." (.89) | Fixed on .90 (KoToolBoxDocker.cpp): the left-edge top limit was a fixed 48-unit strip, now the menu bar's bottom. Not built yet | - |


Read this first. One line per item — only open KRIMBLE_CHANGES.md if you
need the full explanation, reasoning, or diff for a specific fix. Update
this file whenever a bug's status changes; regenerate from
KRIMBLE_CHANGES.md if this file and the changelog ever disagree.

## Now (2026-11-04, updated 8:17 AM MT): builds run on GitHub Actions; 1.0.45-beta still not built
- **Build server gone:** the Oracle server was deleted 2026-11-02. Builds now run from GitHub: Actions > "Krimble Android build" > Run workflow (`.github/workflows/android-build.yml`, entry 365). `BUILD_ANDROID.md` has a note at the top.
- **Run 1 (Nov 3) failed** at cmake configure (`KDECI_ANDROID_SDK_ROOT` not set); fixed in `b278e96`. **Run 2** (Nov 4, 8:15 AM MT) was in progress when this was written; whether the full compile works on GitHub is not confirmed. The 1.0.45-beta code (entries 324 to 364) is still uncompiled and untested on a phone.
- **New release keystore** (2026-11-03): the old one was lost with the server. Phones with 1.0.44 or older must uninstall before a build signed with the new key. The secrets are set in the repo.
- **Pushed Nov 4, 10:2x AM MT, not built (entries 366 to 371):** Color panel height cap only while docked; style sheet as one blue family (window color, flat fields, softer shading, toolbox unshaded); theme selection blues; Silhouette toolbox icons by default; style sheet set again after the theme palette (startup gray, a hypothesis); percentage fills in selection blue instead of orange. Waiting on George: the QuickAdjust and Color Studio logo graphics (B24), the rotation tool arrows, the Preferences keyboard icon, the New dialog white frame, relaunch on multitasking.
- **Pushed Nov 5 (entries 375 to 379), George: "Do your best to make panels that match the mockups":** QuickAdjust and Color Studio rebuilt to follow ChatGPT's mockups (verified by compiling against Qt 5.15 and rendering with real Qt), thin sliders everywhere, Mixer fixes, blue-gray Light/Midlight for the white lines. Still open: the large white box around dialogs, the Preferences keyboard icon, rotation tool arrows, relaunch on multitasking, the Mixer panel against its mockup.
- **Pushed Nov 5 (entries 381 to 385), after George's 12-point list on b065f8f:** close button back (a regression of entry 372), logos left aligned 40%, thin sliders with metal balls, keyboard/Rotate/rectangle icons. **Open:** white frames (not the palette; diagnostic needed), dead space at the bottom of the floating toolbox, toolbox exploding to 8 columns when docked at the right edge, the Undo point / END / Cancel popup with the polygon select tool, Mixer against its mockup.
- **Pushed Nov 5 (entries 386 to 389):** Rotate icon redrawn, polygon bar off, toolbox docking and dead-space fixes, and a TEMPORARY diagnostic: dialogs show dark red / green / blue layers to find the white frame. Remove the diagnostic (end of `KrimbleVisualStyle.h`) once George's screenshot shows which layer is white.
- **Not yet done:** release notes, tag `v1.0.45-beta`, a workflow step that creates the GitHub Release, the Play Store `.aab`.

## Now (2026-10-31, updated 7:15 PM MT): 1.0.45-beta from master (the UI refresh branch is merged)
- **Merged:** branch `feature/krimble-ui-refresh` was merged into **master** on 2026-10-30 at 7:42 PM MT (GitHub API, merge commit `07910db16e`; no file was changed on both sides). Master is the working branch again; the branch is finished. Master's version number is **45**; the next `~/kb-build.sh` builds **1.0.45-beta** with entries 324 to 363. **Nothing in it has been compiled or run on a phone yet.** Riskiest for that build: the new Mixer panel registration, the Quick Adjust merge-down, the style sheet on the toolbox buttons, the Edit points toggle, the new toolbox icon resource in `krita/CMakeLists.txt`. The server did not answer SSH at 7:44 PM MT ("Connection timed out" on connect); the build has not been started.
- **Done on the branch (324 to 349):** QuickAdjust heading is just "QuickAdjust" (324); classic Krita color selector hidden (325); Scale mode has no rotating and the Transform Tool Options have a seventh button, **Rotate** (326-328); Line tool **Thickness** (329); Brushes panel **Size, Opacity, Flow** rows (330) and a **brush name** field (336); **Layer > New > Star...** (331); the 32 old icon PNGs deleted (332); docs (333); QuickAdjust **Keep as layers** toggle (off: merged down on OK), the earlier layer active again, and Quick Adjust first in the Image menu (334); the Brushes panel **never appears by itself** (335); stylesheet **tool buttons app-wide**, toolbox included (337); panels **dock only after a 350 ms dwell** at a side (338); six stale "excluded from toolbox" comments corrected (339); File > New icons at most 64 px, column 30% (340); Color panel **one page** with a **gradient-painted, growing SV square** (341); the **Mixer** as its own panel (342); progress bars and slider fills in **Krimble orange `#FD6001`** (344); the **new main splash** (345); the accent rule, the status bar memory bar in orange (347); **toolbox icons: 32 Full color pictures wired, with a Full color / Silhouette switch in the toolbox menu** (348); **blue glow on checked tool buttons and push buttons** (349).
- **Answered by George (2026-10-30, after 12:35 PM MT):** QuickAdjust: a toggle, not layers by default (done, 334); the Brushes panel attached to an **edge** (dwell added, 338); Line Thickness as the brush's own size is fine; stylesheet: do not exclude the toolbox (done, 337); the brush name field instead of a guess (done, 336). **Still open:** is the object scaled a layer (answered in chat: the active layer, or the selected pixels on it); Scale: dragging inside the box still moves (unchanged).
- **Approved, not started:** smaller sizes of the icon pictures by script (the 240 px pictures are scaled by Qt now); the other stylesheet faults (unverified guesses, not changed).
- **On hold (George, 2026-10-30):** Rounded Box, the Tail option (on Rectangle, Ellipse, Rounded Box), Speech Balloon. **Not toolbox tools**: the toolbox is full.
- **Details:** `SESSION_CATCHUP.md` (decisions), `KRIMBLE_NEXT_BUILD.md` (what to look for on the phone), `KRIMBLE_WORKLOG.md` (push times), `KRIMBLE_TEST_LIST_2026-10-23.md` (branch list B1 to B27), `packaging/android/Toolbox-icon-coverage.md` (icons).

## Older "Now" (2026-10-25; the section above is newer)
### Now (2026-10-25, 2:55 PM MT)
- **Released:** v1.0.29-beta to **v1.0.44-beta** (1.0.44 published by George 2026-10-26, 9:32 PM MT = 03:32 UTC on the 27th; APK `Krimble-1.0.44-beta-Oct25-2229.apk`, 181,273,588 bytes, attached; tag on `f3960e9`, the build commit; verified through the API). 1.0.44 is installed on George's phone. 1.0.43 was published 2026-10-25, 3:09 PM MT.
- **In the repo, not in 1.0.43:** see `KRIMBLE_NEXT_BUILD.md`. Repo version number: still 44 (the next build, 1.0.45, needs the number bumped first). 20 commits (entries 305 to 322) are in the repo and not in 1.0.44.
- **Biggest open problem:** Krimble relaunches when George switches apps (the picture is gone). Likely cause found and fixed in the repo (entry 299: native functions with old Krita names crashed the app on every Back press); a log window (Help > Show Krimble Log...) was added for evidence (entry 300). **Update 2026-10-26 (George sent the log screen of 1.0.44): the restarts are Android's low-memory killer, not crashes:** both recorded ends were "reason 3 (LOW_MEMORY)": one while Krimble was cached in the background (importance 400, "sits in the background too long"), one while it was in the foreground ("[OOM KILL] oom", importance 100: the "crash in the type tool"). So the 299th fix was not the (only) cause: Krimble holds too much memory for Android. Next: the memory trail (entry 319) shows what holds it; then lower it (and swap or release memory when going to the background).
- **Every push with its time:** `KRIMBLE_WORKLOG.md`. **Full explanation of each change:** `KRIMBLE_CHANGES.md`. **George's test list:** `KRIMBLE_TEST_LIST_2026-10-23.md` (items up to 67). **Where to pick up:** `SESSION_CATCHUP.md`.

## Older list (September 2026; kept as it was, not kept up to date)

## Bugs
1. Krita icon instead of Krimble icon — FIXED `a4a5b53`
2. Brush presets open on load — LIKELY FIXED `a73387e`, unconfirmed on-device
3/6. UI-scale-on-startup dialog / zoom scale — FIXED (2026-09-03)
4. Contrast doesn't reach full black/white — FIXED (2026-09-03)
5. Resize handles hard to grab — OPEN, not investigated
7. Window docking broken — FIXED `c50f03a`, unconfirmed on-device
8. Transform tool does nothing — FIXED `05d1fc1`
9. Brush painting lag — OPEN, needs on-device profiling
10. Type tool does nothing — OPEN, needs on-device repro; tool disabled in KoToolRegistry for now
11. Cartoon mascot in support screen — USER-OWNED, not Claude's task
12. Docker panels render as unmanageable strips — FIXED, two contributing bugs: `c50f03a` (global setAllowedAreas contradiction) + `af46ff2` (4 dockers defaulting to DockRight). Unconfirmed on-device.
13. File dialogs wrong default size — FIXED `4016d2b`
14. Dialog size/position not persisted — FIXED `c27416b`
15-17. Convert to Profile / Shortcuts / Toolbar customization missing from Edit menu — FIXED `623f3c5`
18. Assign Profile doesn't exist — OPEN, not investigated
19. Purge missing — NOT A BUG, already exists in Image menu
20. Step Forward/Backward missing — NOT A BUG, Undo/Redo already covers it (Krita's Undo isn't a toggle)

## Standing rules
12 rules governing all Krimble work — see "Standing rules for this fork"
section in KRIMBLE_CHANGES.md. Not duplicated here to avoid two copies
drifting out of sync. Key ones worth remembering without opening that
file: no change without showing the exact diff and getting explicit
approval; no batching multiple files under one approval; every fix needs
both an inline code comment AND a KRIMBLE_CHANGES.md entry; never write
"the industry standard" in README.md/KRIMBLE_CHANGES.md (use "industry standard");
mobile-first design priority, then industry-standard parity.

## Website / Forum
- krimble.org: LIVE, images uploaded and confirmed rendering
- forum.krimble.org: IN PROGRESS — Flarum zip uploaded to
  `~/krimble-forum/`, extraction in progress as of 2026-09-10, DB
  `dcitzdte_flarum` already created with full privileges, subdomain
  Document Root not yet pointed at `public/`

## Build
- Server: Oracle instance `instance-20260819-1011`, NDK `27.3.13750724`
- Last confirmed: `libkrita_arm64-v8a.so` compiles and links clean
  (2026-09-06). No confirmed packaged APK yet — full cheat sheet at
  `claude/Krimble-build-cheatsheet.md`

Last updated: 2026-10-30 (the branch section at the top); the 2026-10-25 "Now" part and the bug list below are older (bug list: 2026-09-10)

## Closed or decided by George, 2026-10-30, 6:35 PM MT
- **Scale** acts on the active **layer** (the selected pixels of it when there is a selection) on a raster layer, and on the selected **objects** on a vector layer.
- **The transparent default brush is fixed** ("back to normal").
- **Rounded Box is not a tool.** It is a setting in the Rectangle tool's options (the box preferences). The **Tail** and the **Speech Balloon** are features to add to a box or an oval; **no separate tool and no separate toolbox icon** for any of them. Still on hold.
- **The stylesheet "faults"** (combo and spin arrows, checkbox indicator, slider handle height, colors vs theme) were my guesses from reading the code, never seen on a device: dropped unless George sees a problem.
- **Quick Adjust:** complete the ChatGPT dialog, do not replace it (352nd entry). George, 2026-10-30: "I Did not say the mockups logo is left out. I said it shouldn't say KRIMBLE."; of the K and paw mark: "no. QuickAdjust should have its own logo, a big bold stylize QuickAdjust."; of the code-drawn version (355th): **"not drawn in code. I will provide a graphic."** So the heading is the plain "QuickAdjust" label again (356th) **until George's graphic arrives**; the graphic must not say Krimble. The row pictures and the Preview switch of the 352nd entry are also drawn in code; George has not said whether they should be graphics too.
- **The Play Store .aab** made before is out of date; **another is made when release candidate 1 (rc-1) is reached.**
- **The full-APK 16 KB alignment check was completed.**
- **The Flarum forum setup was completed.**
- **Channels docker:** the panel **exists** (George, 2026-10-30: "I think the channels docker/panel exists?" Yes: it has per-channel thumbnails and visibility boxes). Only **Ctrl+click to load a selection** is dropped (no keyboard). Single-click isolation (hide the other channels) is **not decided**; the line that said the Channels docker was dropped was wrong.
- **Toolbox exclusions (George), recorded 7:12 PM MT 2026-10-30:** "The four tools you listed are supposed to be commented out." = **Dodge, Burn, Colorize Mask Editing, Enclose and Fill** (the four tools with no new graphic). Then: **"keep ruler and reference images."** (so Ruler/Measure and Reference Images stay in the toolbox; they were never among the four). **Dodge and Burn were already commented out** (George, 2026-10-20: "Dodge and Burn don't work. It's just black and white. Comment out these tools for now."): my earlier statement that they are in the toolbox and keep their own icons was **wrong**. **Done in the 357th entry:** Colorize Mask Editing and Enclose and Fill are now commented out too (not registered; their code stays). Path-Based Selection and Assistant are registered and stay (George has not said otherwise). Consequence: **colorize masks can no longer be edited with a tool** until Colorize Mask Editing comes back.

### The toolbox is 32 tools (George, 2026-10-30, 7:28 PM MT: "we should have 32 tools.")
The 32: Move; the 8 selection tools (Rectangular, Elliptical, Freehand/Outline, Polygonal, Magnetic, Contiguous, Similar, Path-Based); Crop; Color Sampler; Healing Brush (Smart Patch); Freehand Brush; Smudge; Soften; Eraser; Gradient; Fill; Pen (Path); Edit Shapes (the arrow); Text; Rectangle; Ellipse; Line; Polygon; Pan; Zoom; Transform; Rotate; Assistant; Ruler/Measure; Reference Images. **Done in the 358th entry** (before it, the phone showed 26: the Android-only list `krimbleHiddenOnMobile` in `KoToolBox::addButton()` (George, 2026-10-26: "For mobile, comment them out.") also hid Assistant, Ruler, Reference Images and Path-Based Selection; the 357th entry\'s statement that Ruler and Reference Images "stay in the toolbox" was wrong for the phone). Now only **Colorize Mask Editing** and **Enclose and Fill** are out (no picture; commented out of the registry too). **Not in the toolbox:** Dodge, Burn (commented out 2026-10-20), the Select Shapes tool (no button, it is the default tool). The arrow picture is the **Edit Shapes** tool (`shape_handling`), not Select Shapes (mapping fixed).

### Select Shapes and Edit Shapes (George, 2026-10-30, 7:35 PM MT)
George: "I think you should have left it. Edit shapes can be a toggle or something." **Done in the 359th entry:** the arrow button (his picture) is the **Select Shapes** tool again (the black arrow: a whole vector object); the **Edit Shapes** tool (the white arrow: points and handles) has **no toolbox button**; it is the **Edit points** button in a new row, **Whole object / Edit points**, at the top of the Tool Options of Select Shapes (and of Edit Shapes, to go back). Still **32 buttons**. The 358th entry's move of the picture to Edit Shapes was my decision, made without asking, and is undone. Startup tool: George, "kritas default tool is the brush, much to my dismay" (not changed; I offered to start on Move).

### The tool the app starts on is the Hand (Pan) tool (George, 2026-10-30, 7:39 PM MT)
George: "One of the very first changes we made was a massive effort to create new values for shuffling the tool order and put the hand tool as the default (which it is now) instead of the brush (which it no longer is). Why don't your notes reflect that?" **The app starts on the Hand tool, not the Brush; this is a standing design decision, and nothing is to be changed about it.** What can be checked in the code: the Hand tool factory (`plugins/tools/basictools/kis_tool_pan.cpp`) has `setSection(ToolBoxSection::PSOrder)`, `setPriority(0)` (the lowest number, the one the tool manager prefers) and `setToolBoxPriority(220)`; the Krimble order values of the other tools are Krimble settings too (the notes of 2026-09-06 and 2026-10-02 say the Type tool's priority is 1 in PSOrder, where upstream Krita uses 5). **What the notes do not have:** an entry that says "the app starts on the Hand tool" and records the work of setting the order values; I did not find one in `KRIMBLE_CHANGES.md`, and I did not look for it before answering. My statements of 2026-10-30 that "Krita starts with the Freehand Brush active" and my offer to "start on Move" were wrong and are withdrawn. Not verified by running the app.
