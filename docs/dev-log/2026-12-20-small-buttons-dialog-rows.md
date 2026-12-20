# Krimble: small-button and dialog-row audit

**Rule #1: Questions are not instructions.**

## Reproduced problems

| Dialog | Reproduced | Fix |
| --- | --- | --- |
| Text Tool | Android screenshot: formatting and action strips stacked, including outlined single-letter toggles and the favorite star. Font, Size, and Color consumed three rows. | Dedicated compact layout, borderless glyphs, sticky editor, slim scrollbar, and a single footer. Earlier change on this branch history. |
| Batch Process (script view) | Qt preview: the short Help action inherited the large pill outline. | Short plain actions use an unframed face; active/keyboard states remain visible. |
| Krimble Log | Qt preview: Copy was included in the borderless sweep. | The owner requested its outline back. Copy now opts out of the shared borderless style. |

Reviewed 88 distinct source files spanning shared chrome, main dialog implementations, and a sample of custom dialogs. The three entries above are the dialog problems reproduced, not an exhaustive list of runtime regressions. Standard confirmation button boxes, dedicated color swatches, and toolbox-specific controls keep their existing treatment. The separate stroke overlay has an intentional narrow-width fallback and is not a dialog.

## Shared changes

- Remove idle, checked and pressed outlines for plain 1–4 glyph captions, icon-only buttons, and small arrows drawn by the shared style. Count visible graphemes, excluding mnemonic markers. Paint checked/pressed states with a theme fill; keyboard focus keeps a tinted fill. Keep native confirmation boxes and controls explicitly marked to retain their outline.
- During Android dialog fitting, inspect button rows themselves. Retain rows that fit; wrap only genuinely wide button strips into compact rows, preserving groups separated by a flexible spacer when possible. Mixed-control rows still use their existing fitting rules.

## Verification

Compiled and exercised the production `KrimbleButtonStyle` and dialog row helper in Qt 5. Checked short and long captions, glyphs, mnemonics, active/focus states, confirmation exceptions, and retained arrow rendering. Checked full-width rows, compact wrapping, a paired Cancel/OK group, narrow single-column fallback, and mixed rows. Rendered the real Text Tool, Batch Process and Krimble Log offscreen; Text Tool before is the submitted Android screenshot. Android device, theme/locale extremes and plugin-specific dialogs still need an in-app walkthrough. No APK produced by this change.

The standalone check in `tools/textdlg-bench/shared-ui-smoke.cpp` can be compiled with Qt 5 Widgets and the include directories `libs/ui/krimble` and `libs/widgets`, then run with `QT_QPA_PLATFORM=offscreen`.

## Copy button follow-up

Restored the theme's normal outline on **Copy** in Krimble Log only, using the existing per-button style opt-out. The Copy action and the shared small-button rule are unchanged. Source routing checked; no Android build run.
