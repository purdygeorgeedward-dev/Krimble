# Krimble: blank Android start screen and Recent Files in Open

**Rule #1: Questions are not instructions.**

The Android start screen is a blank themed surface when no document is open. The inherited dashboard content is hidden together: recent tiles, shortcuts, news, help and support graphics, and placeholder text. Do not substitute another dashboard. The existing File and Edit menu actions remain available; the empty start screen retains the paste and drop hooks. Non-Android welcome screens are unchanged.

On Android, File → Open shows Recent Files with **Open**, **Browse…**, and **Cancel** if there is usable local history. Browse uses the existing Android storage picker; with no history File → Open goes directly to the picker. The same existing recent-file model and common open-document path are used, with no deletion or migration of history. File → Open Recent remains available. Import and Open as Layers are unchanged.

Qt 5 offscreen checks covered the hidden dashboard (including when child controls try to show), empty history, Browse, Cancel, opening a local path, and retaining an Android content URI. The production Android window and system picker were not run; no APK built. Mauve retains the darker start-screen background and the menu bar and toolbar are unchanged.
