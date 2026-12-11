# Krimble button-fit audit (build 96)

The source inventory covers all 283 checked-in Qt Designer forms. It found 216 forms with 1,024 standard button controls (including check boxes, radio buttons and button boxes). The scan includes desktop or plugin forms that Android may not ship. It flags explicit maximum widths on text buttons, not intended fixed sizes on icon-only controls. The C++ review focused on the shared button style and mobile controls constructed outside those forms.

| Area | Finding and change |
| --- | --- |
| Shared icon-and-text buttons | A tall button could use its extra height to add horizontal insets, leaving insufficient room for its label. The inset now stops at the space left after the icon and label. |
| Menu tool buttons | The pill painter drew the label but skipped the menu indicator, including a separate split-menu hit region. Menu-bearing tools use Qt's native renderer for that region. |
| Hue/Saturation adjustment | Reset was hard-capped at 80 px. It now uses its translated label and style to determine the width. |
| Polygon and Magnetic selections | The detached action bar could clip beyond the canvas. It reflows vertically when three labels do not fit and recalculates when the canvas resizes. |
| Brushes, Batch Process, Krimble Log | Secondary actions no longer stretch arbitrarily; they keep their natural widths. The primary Batch action keeps its prominence. |
| Help and Gradient | The earlier Help patch keeps Close compact; the earlier Gradient patch matches Add and Edit and stacks the multi-point controls. |

Run `python3 tools/button-audit/scan.py` for the source inventory. Run `tools/button-audit/run.sh` with Qt 6 development headers and a C++ compiler for the offscreen test. The test uses the real Krimble style, selection row and Batch/Log dialogs. It checks 320, 360 and 412 px portrait widths and a 740 px landscape width, long translated selection labels, and split-menu arrow and hit testing. The Help bench is separate: `tools/help-bench/build_help.sh`.

This is not a handset-wide sign-off. The layout of settings pages and optional plugins on an installed Android build, every shipped locale, increased Android font scaling, and toolbar/dock configurations not in the harness still need manual checks.
