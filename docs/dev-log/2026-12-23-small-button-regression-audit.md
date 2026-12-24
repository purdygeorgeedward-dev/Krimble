# Small-button style regression audit — 2026-12-23

Scope: the shared rule introduced in `5258d580`, its push-button primitive, tool-button complex control, label and sizing dispatch, and prior related dialog-row change. This is a source audit, not a complete device walkthrough.

## Findings and resulting changes

| Area | Source finding | Handling |
|---|---|---|
| Canvas Size | Nine fixed 25-unit QPushButtons; icon-only condition hides their faces, and some icons can be null depending on anchor and resize direction. | Explicit directional role on all nine. Compact existing nudge bevel; original icon sizes, checks and positions unchanged. |
| Transform | Eight checkable, autoexclusive arrow-only QToolButtons; icon-only style suppresses frames. | Explicit directional role, original reference-point actions and dimensions unchanged. |
| Configure Toolbars | Four fixed 36-unit QToolButtons, 24-unit icons, icon-only and disabled states. | Explicit directional role, including disabled buttons; no layout change. |
| Native raised arrow buttons | The generic rule explicitly matched arrowType without text; idle faces became transparent. | Exempt genuinely raised direction arrows; center a square bevel within their existing geometry. Flat auto-raise and menu buttons are not converted. |
| Tab navigation arrows | Generic borderless dispatch ran before the established tab-specific 2-unit bevel. | Exempt tab children from that dispatch so the existing tab painter/base style handles them again. |
| Move tool Nudge | Eight custom KrimbleNudgeButton controls paint their own 3-unit bevel and arrows; unaffected by the shared proxy. | No change. |
| Scrollbars | Independent complex-control painting, including the end treatment, not in QPushButton/QToolButton rule. | No change. |
| Layer Docker | Raise/Lower are explicitly auto-raised flat toolbar actions next to duplicate, properties and delete. | Preserve original flat action strip. Do not add bevels. |
| Text Tool, Batch, other plain icon/short-caption actions | Generic rule remains intentionally borderless at rest, with active/focus fill. Copy in Krimble Log already uses krimbleKeepOutline. | Keep their previous authorized treatment. |
| Confirmation boxes, color controls, toolbox, Color Lab | Existing exclusions preserved; no broad style changes. | No change. |
| Dialog button row reflow | Separate compact-row helper only wraps wider rows, not a directional-bevel painter. | No change. |

Other potential false positives: 1–4 visible grapheme captions can include substantive standalone actions such as Save/Open/Undo; theme/localization and unusual plugin-specific icon buttons need contextual in-app inspection before changing them. Tool buttons with menus have a separate complex-control path; no blanket conversion to framed directional controls. Resource-loaded arrow icons do not necessarily carry a Qt theme icon name, which is why the identified icon-only grids are explicitly marked rather than guessed from artwork. No unrelated icon, menu, theme or layout changes.

## Canvas Size undo
Both transparent resize and colored extension used the generic Resize Image command name. Pass the same localized Canvas Size name at the CanvasSizeOperation entry point; colored extension receives an optional action name while other callers retain the original default. Image Size (Scale Image) and Crop Image remain untouched.

## Verification
The prior shared-ui smoke test only checked for arrow pixels (and expected an unframed face), so it failed to catch loss of the bevel. Updated it to check the face's corner, blank/selected/disabled anchor states, fixed compact sizing, tab-arrow frame, flat auto-raise arrow, plain icon-only control, and the prior short-caption/confirmation/row checks. Requires Qt development libraries to run. The current computer has no Qt Widgets development installation; the Android dependency registry is also blocked. Source checks and this commit's diff can be verified, but the Qt smoke executable and Samsung phone walkthrough are still pending. No new artwork or Android build produced.

Device checklist: Canvas Size grow/shrink and select each anchor; Transform reference points; toolbar reordering enabled/disabled; tab overflow; Move Nudge, scrollbars, layer strip; Text and Batch dialogs; transparent and colored Canvas Size Undo/Redo; Image Size and Crop history labels. Check both dark and light themes at narrow portrait and landscape widths.
