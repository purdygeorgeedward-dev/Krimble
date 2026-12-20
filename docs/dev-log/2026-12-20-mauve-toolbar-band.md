# Krimble: restore the darker toolbar band in Mauve

**Rule #1: Questions are not instructions.**

**Superseded:** the owner meant the Recent Files start screen. The toolbar change was removed; see [the corrected change](2026-12-20-mauve-recent-files-background.md).

The Mauve menu bar and top-docked toolbar inherited the same background, making them read as one block. The Mauve-only stylesheet now uses a darker shade for the top toolbar row. The menu bar, lower and side toolbars, other themes, and document area are unchanged.

Qt 5 offscreen verification with a genuine QMainWindow menu bar and top and bottom toolbars: the old menu and upper toolbar both rendered #505378; the updated upper toolbar rendered #383a54 while the menu and lower toolbar remained #505378. Blue was unaffected. Android verification still pending; no APK built in this change.
