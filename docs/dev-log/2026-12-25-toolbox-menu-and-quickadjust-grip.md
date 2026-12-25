# December 25, 2026 — toolbox checkmark and QuickAdjust grip

George reported that the toolbox displayed two columns while its pop-up menu checked one, then supplied a screenshot of QuickAdjust showing three grip lines. He approved correcting both at 15:01 MST.

- Toolbox: the four existing checkable column actions now derive their checked state from the live KoToolBoxLayout geometry and its one-icon minimum size, using the same integer division as the grid. Fallback to the requested count only when geometry is unavailable. No resizing, preference writes, docking behavior, color-well changes, or menu redesign.
- QuickAdjust: opt in to the same six-line, whole-device-pixel grip treatment used on Tool Options. The existing three-line grip remains unchanged for all other shared title-bar callers. No title art, controls, dialog dimensions, drag behavior, or assets changed.

Verification: source matches the layout's width/height and icon-size calculation. Modeled 10 grid count cases (including mismatched saved counts, width boundaries, and invalid geometry) and 165 grip-height cases (36–200 physical pixels); all passed. Verify Android visually with one- through four-column toolbox, locked/unlocked, portrait and landscape, and QuickAdjust grip/drag. No new Android compile or APK/AAB build initiated. RC-2 remains the existing release candidate.
