# Krimble developer journal

## 2026-12-11 · Build 96 candidate

Krimble is the first development and release priority. This journal records source and test milestones; [the build log](../KRIMBLE_BUILD_LOG.md) is for successful builds, not candidates. See the [handoff](DEVELOPER_HANDOFF.md) for the current build and phone checks.

| Source milestone | Change | Evidence and limits |
| --- | --- | --- |
| `1855729` | Candidate includes continuous brush drags, visible Reset Brush restoring the shipped 40 px Basic-5 default, stroke previews instead of brush photos, and fixes for Save As resizing, Resize Canvas extension color and Recent Files overflow. | Targeted desktop Qt checks; no Android run confirmed. |
| `d0a39ae`, `45a31da` | Gradient Apply consumes pending points before scheduling paint, avoiding synchronous re-entry. Multi-point options fit mobile; conventional Add opens from the full button. | Isolated tests reproduced the old nested Apply and checked one operation for Path and Spread. Qt tested the Add menu at narrow widths. |
| `3e2a1bb` | Bundled Help covers the ten main menus, with 12 offline illustrations, black on white, Find/Go to, and a compact Close. | Compiled the Help dialog with the bundled resources and checked small portrait and landscape layouts. |
| `1aa5928` | Audited 283 Designer forms, fixed clipped labels and split-button affordances, reflowed selection controls, and added the multi-point gradient Help section. | Targeted Qt regression checks at 320, 360 and 412 px portrait widths and 740 px landscape. This was not a full Android or locale sweep. |

Mobile panel direction: tabs, not vertically stacked docks. The candidate tabs a reattached panel when it finds a visible dock on the same side. It does not migrate a saved stack; test upgrades separately from fresh installs. Do not treat the legacy `master` stacking path as the intended mobile layout.
