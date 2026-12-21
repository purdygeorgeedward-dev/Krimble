# Smart Compression: phone layout and oversized-dialog audit

December 20, 2026 (El Paso) · Dot · cumulative Krimble 1.0.106-beta

## Smart Compression panel

Redesigned the floating/docked Smart Compression panel on Android using the Type tool's compact approach: smaller header, short labels, tighter rows, a Protection selector, no inline descriptions, and compact controls that wrap only when necessary. The region tools appear in Regions mode only. Original and Compressed previews remain side by side. Settings scroll if needed; Save JPEG stays in the right-aligned footer and does not stretch. The panel's old desktop layout and compression/export behavior are unchanged. The separate JPEG export tabs were not modified.

Ran the actual production panel offscreen with Qt 5: widths 300, 320, 360 and 393 × heights 240, 385 and 600, including scroll viewport, Regions, preview updates, full Save reachability and signal, Protection UI/getter/event, and numeric settings. Desktop mode did not gain the compact selector/scroller. No Android build or on-device verification.

## Oversize audit (read-only)

Coverage: 281 Qt Designer forms and 175 non-test dialog source files, against exact .106 commit 0ef629662086c36eec36e4e5f7c93ccd46124fb7. This is a source inventory, not a claim to have opened every runtime dialog. Smart Compression oversize was reported with Android screenshots; the other findings distinguish verified source constraints from candidates.

| Priority | Dialog | Verified source constraint |
|---|---|---|
| High | Fill Layer | Direct QDialog form minimum 700×430 (wdgdlggeneratorlayer.ui). |
| High | Recover Files (unnamed autosave recovery) | Own window minimum 650×500 and large preview (KisAutoSaveRecoveryDialog.cpp). |
| High | Create/Edit Resource Bundle | Direct QWizard minimum 730×510 with desktop sidebar (wdgdlgcreatebundle.ui, dlg_create_bundle.cpp). |
| High | Embed Tags | Fixed to desktop contents; both lists have a 350-unit minimum height (dlg_embed_tags.cpp). |
| Medium | Filter Configuration XML | Own 500-unit minimum width when exposed (kis_filter_selector_widget.cc). |
| Medium | Text Property Configuration | Own minimum 500×300. |
| Medium | Edit CSS Style Preset | Own minimum 600×450. |
| Medium | Glyph Palette | Own minimum 500×300. |

Prioritized candidates for live confirmation: Manage Resources and Resource Libraries, Filter Gallery and Filter Layer/Mask, Layer Styles, Animation Import and Render, optional RAW Import. TIFF/JPEG XL are lower priority: the generic export dialog already scrolls settings separately from OK/Cancel.

The shared Android fitter caps desired size then expands it to the minimum size hint; a hard root minimum can undo the cap, and a largely width-triggered reflow misses height-only overflow. Prefer dialog-specific reflow and a scrollable body with reachable, non-stretched actions. No other dialogs changed. Brightness/Contrast's Cancel label and QuickAdjust responsiveness are separate reported issues.

## Follow-up · Remove the remaining empty area (Dot)

Replaced the fixed 385-unit compact height with the current settings content plus the header and Save JPEG footer. The body no longer stretches to consume surplus height. The footer stays directly under the settings and stays visible on short screens while the settings scroll. The empty savings label no longer takes a row. The floating panel recalculates when its content changes (including Regions and preview details), and widescreen/desktop layout is unchanged.

Compiled and ran the production Qt 5 panel across 12 width/height combinations (300–393 wide, 200–600 tall) and toggled Regions with a size preview. Verified tight footer spacing, button visibility, scrolling at short heights, no horizontal cutoff in the tested cases, no extra content height when tall, and unchanged desktop layout. No Android build.
