# 2026-12-25 — Venus in Furs chrome fixes

Owner requested three changes, using his device screenshot: dark blue top title bars with existing window gadgets preserved; adjoining raised toolbox buttons with smaller shadows; shorter status bar. The existing Brimstone palette had been parked on Dec 7 and was absent on clean installs, though retained installations could still display it. Restore only the original palette file to the install list. Add a Venus-specific flag without reactivating the previous full Brimstone style, so other themes retain existing appearance and behavior.

- Native MDI title painting keeps Qt's min/max/close hit rectangles, draws navy (#000080) on the title region and uses the existing window icon. Dock and custom dialog titles use navy with white titles/grips, retaining the neutral button faces.
- Raised toolbox buttons fill their existing cells, with approximately symmetric 1–2 logical-pixel bevel/shadow instead of the previous larger shadow. Compact layout removes section gaps in Venus without persisting the compact setting for any other theme.
- The Venus status bar is capped at 28 logical pixels, with scoped child controls capped at 24. No global control sizes changed.

Verification: inspected source diff and whitespace checks (eight source/config files). Qt development libraries were unavailable in the current checking environment, so no compile or phone verification was performed. Next approved build: verify changing to/from Venus, normal and floating windows/title gadgets, raised-tool layout, progress and cancellation, and status bar in both orientations. Separate Dark Modern native theme crash is awaiting approval and was not changed. No artwork, icon, or README changes; no build was started.
