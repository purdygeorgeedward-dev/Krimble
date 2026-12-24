# Restarts when switching apps

Started 2026-12-24, 4:25 AM MST. Branch `dot/krimble-1.0-rc`.
Each point is marked **seen** (in a log or test), **code** (read in the source), **docs** (Google's documentation) or **theory**.

His words:
- 4:25 AM: "Figure out how to stop Krimble from restarting from switching between apps."
- 4:28 AM: "Why doesn't Krimble use its own swap file?"
- 4:31 AM, after the causes and fixes were listed: "Implement all fixes."
- 4:33 AM: "As always, document everything. Keep notes in the dev log. There have been challenges recently building the app. See if the block is still there."

## Causes
1. **Android ends Krimble to free memory.**
   - Seen (Oct 26 log): LOW_MEMORY while CACHED, in the background.
   - Seen (Nov 21 log): about 520 MB in the background with only 1024 x 1024 images opened.
   - Seen (Nov 21 log, build 73, Don'tCrash in the build): one process from 12:07 to 15:33, with nothing logged from 13:33 to 15:32 and no restart.
   - Don'tCrash was deleted Nov 24 (891st) as a blur suspect. The Nov 30 log showed that the blur came from a negative zoom; the 1% floor is in this branch (`2026-11-30-blur-bug.md`).
2. **The Back fix (808) probably never runs.**
   - Docs: an app that targets API 36 gets no KEYCODE_BACK on Android 16. https://developer.android.com/about/versions/16/behavior-changes-16
   - Code: targetSdkVersion is 36. Seen: the phone runs Android 16.
   - Seen: the Nov 21 run ended with onDestroy, isFinishing=true. Theory: Back caused it. The log does not say so.
3. **The swap file did not help.**
   - Code: it holds image tiles only. Undo tiles start moving at about 27 MB, all tiles at about 1.2 GB on this phone. Nothing ran on leaving the app.
   - Code: tiles moved to the file went to a spare list and a memory pool, so Android did not get the memory back.

Correction to older notes: "stop org.krimble due to SPEG" is Samsung's own step after an install or update (reported by other app developers), not a memory kill.

## Changes
- **Don'tCrash is back** (`KeepAliveService.java` from release-1.0.79, `AndroidManifest.xml`, `MainActivity.java`). Status is on the first line of Help > Show Krimble Log. Started with `startService` instead of `startForegroundService`, so closing Krimble right after it opens can't crash it. The battery permission and question from .75 (856th) were not brought back.
  - This service first came in 1.0.72. The rule "nothing from 1.0.72" was written for `fork-1.0.71`. He was told that the service had been a blur suspect before he said "Implement all fixes." Nothing else from .72 is in this change.
- **Back works again:** `android:enableOnBackInvokedCallback="false"`. Google calls this opt-out temporary; a later target API will need the new Back API.
- **Image swap on leaving the app** (`MainActivity.onStop`, `swapOutImages` in `krita/main.cc`, `KrimbleTileSwap.h`, `kis_tile_data_store.cc`):
  - Moves all image tiles that are not in use to the swap file, in batches of 128. Runs after the autosave and stops when Krimble is in front again.
  - Skipped when the swap file would pass half its limit (result -2) or the phone has less than 512 MB to spare (-3); -1 means no image is open.
  - The memory trail in Show Krimble Log gets a line: "image swap, N MB moved to the swap file".
- **Tile memory on Android** (`kis_tile_data.cc`): 8-bit and 16-bit tiles come from malloc instead of the pools, so the memory can go back to Android. Other systems are unchanged.
- **Two old Krita faults on a failed swap write:** the place in the file was not given back (`kis_swapped_data_store.cpp`); an old address could be used again (`kis_memory_window.cpp`).

## Tests
- Java: all files in `org/krimble/android` compile against Android 15 (API 35) classes and the real Play Billing 9.0.0, with stand-ins for Qt and SDL. This includes `DonationProductView.java`, which stopped the first RC1 build.
- C++: the four tile files pass `tools/syntax-check`. The new parts of `main.cc` were checked separately, with stand-ins. `tools/check-jni-names.py`: 11 methods, 0 missing.
- The real tile engine was built and run on Linux with the Android memory branch on (malloc_trim in place of Android's purge) and a stand-in for the settings class:
  - 265 MB moved in about 0.3 s; process memory 282 MB to 71 MB. All 12,000 tiles read back correct in about 0.5 s.
  - 15 s of swapping while 4 threads read and made tiles: about 150,000 checks, 0 wrong. Three runs, plus one with AddressSanitizer: no memory errors.
- **Not tested:** an Android build, the phone, drawing speed with the new tile memory.

## Test on the phone, after a build
1. Open an image, switch to another app for a while, come back.
2. Press Back on the main window, then reopen Krimble.
3. Press Back with a dialog or menu open: it should close.
4. Open a big layered image, leave, come back: check for a delay, then Help > Show Krimble Log for the Don'tCrash and image swap lines.
5. Check that images still open upright and sharp (the old suspicion about Don'tCrash).
6. If it restarts, save the log.

## Still open
- Restarts while Krimble is in front (OOM kill, seen Oct 26) need lower memory use. Not covered here.
- Play Console: `specialUse` must be declared, with a description, the effect if interrupted and a video. Google reviews it and can refuse it.

## Build block, checked 2026-12-24
| Run | Time (MST) | Result |
|---|---|---|
| 51318098403 | Dec 23, 4:52 AM start | Native build finished. Java failed: `DonationProductView.java:63` |
| 51335924845 | Dec 23, 6:32 AM start | KDE 403 on cloning the build tools |
| 51448921924 | Dec 23, 3:04 PM start | GitHub mirror worked for the clones; KDE 403 on the prebuilt libraries |
| 51484285281 | Dec 23, 6:39 PM start | Same as above |

- invent.kde.org refuses GitHub's machines (HTTP 403). The code is not reached. The Dec 20 build (50663542774) worked.
- 4:40 AM Dec 24: invent.kde.org answers 200 from Claude's workspace. That is a different network, so it does not show that GitHub's machines are let in again. Only a run on GitHub can show that. None was started.
- Other projects report the same 403 on GitHub's machines: https://github.com/tuna-os/tromso/pull/713
- The mirror on github.com/KDE has the build scripts, not the prebuilt libraries (`teams/ci-artifacts/krita-android-arm64-v8a`). The workflow caches only ccache, so every run downloads the libraries from KDE.
