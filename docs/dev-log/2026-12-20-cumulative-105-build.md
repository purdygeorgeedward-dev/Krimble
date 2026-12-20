# Krimble 1.0.105-beta build manifest

**Rule #1: Questions are not instructions.**

2026-12-20 · Dot · cumulative signed Android owner build. The review branch contains the full set of staged post-.104 fixes, not just Batch Process. No GitHub release is published by this workflow.

- Last .104 signed run: 50495555592; build baseline includes its source and later .104 documentation.
- Main review: f08a71e33334ea62039fe6f8b8979966731d42df. Android numeric entry, Text Tool layout (including compact controls), small-button and dialog layout, Dark Modern fields and menus, Mauve background, blank canvas start and File > Open recent files, Toolbox icon sizes 18x18 and 20x20, and all confirmed Batch Process edits.
- Reconciled from toolbox review: Light Modern selection and Cat Grey toolbox/menu contrast (6a97db0), active/inactive panel bevels (fb258da), left-docked Toolbox highlight only (06e6b71). Merged overlapping theme and Toolbox files without dropping the morning’s changes.
- Batch Process: compact right-aligned footer and recipe actions, selector rows, four Size diagrams on one row and pixel field beside Size, editable Quality percentage, optional filename tags with conversion defaults cleared, paragraph removal, no idle script-error gap. Existing resize/export behavior is preserved.
- Version and signing: Android 1.0.105-beta; run the existing signing workflow on the build branch, without changing the signing path.

## Attempt 2

- Run 50630227114 stopped in Android Qt 5 compilation: `dockWidgetArea` takes `QDockWidget *`. Match that type in the left-highlight helper; no behavior change. The missing APK at the signing step was a consequence, not a signing failure.
- Includes the subsequently approved Panels menu update (369f1ee): bold TOOLBOX, uppercase TOOL OPTIONS, LAYERS, and COLOR LAB only in the menu. The retry retains all confirmed changes from attempt 1.
