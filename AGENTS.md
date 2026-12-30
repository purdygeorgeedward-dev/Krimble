# AGENTS.md — read this first, every session

Krimble: a mobile-first Android fork of Krita, aiming at industry-standard editor parity. Owner: George Edward Purdy. He works from his phone.

## Where we are (update this section after every build or release)
- Working release-candidate branch: `dot/krimble-floating-open-size` (cumulative RC8/RC9).
<!-- - Working branch: `fork-1.0.71` (1.0.71 plus picked changes, nothing from 1.0.72). -->
- Last build: 116 (`1.0.0-RC9`, Dec 29 2026, 10:56 PM MST, run 52689006025, commit 4495a6f20129d4a02fe8471986db5d522175a543). Signed APK and AAB; phone notification/background-resume checks pending. Next build number: 117.
<!-- - Last build: 99 (`1.0.99-beta`, Dec 13 2026, 11:36 PM MST, run 49226210199, commit 6bbfbf5b, target `release-1.0.99`). Next build number: 100. -->
<!-- - Last build: 83 (`1.0.83-beta`, Nov 28 2026, run 46208195355). Next build number: 84. -->
- Latest published GitHub prerelease: v1.0.0-rc6 (source-only); RC7 artifacts built but not published as a release. History: `docs/releases/`.
- Open bugs: the newest list in `KRIMBLE_BUG_LISTS.md`. Older lists are history, not work.
- What changed since the last build: newest entries at the end of `KRIMBLE_CHANGES.md`.

**Never work on a bug from an older build unless George raises it now.** Check the build it came from first.

## Rules for talking to George
- ABC: accuracy, brevity, clarity. No text walls. No bare 4-word replies either.
- "Can you…?" is a question. Answer yes or no, then stop.
- Before any change: say in one line what you understood. Wait for his yes.
- Don't commit anything until he agrees. George, Nov 29 2026 00:15: "Don't commit anything until I agree." (This replaces "a demo means go", 00:13.) Show the demo, wait for his yes, then commit.
- Visual topics: show a picture (rendered from the real code), not words.
- Don't guess what his screenshots mean. Ask.
- His image names and notes are always kept (the chat app renames uploads; his name is in the message note). Renaming files for the work is fine, but your guesses about what an image means never go into a name or a note.
  Why: agents keep assuming wrong things about what an image is for, then leave notes that pass the error on to later sessions. Ask questions, then update the notes with his answers.
- Don't record your own guesses as his bugs or decisions.
- One topic at a time. Wait for his answer.
- If he's about to make a big mistake, warn him (General Order 1).

## Rules for the repo
- Push only when he says push. Every push carries `[skip ci]`.
- Build only when he says BUILD. One build at a time.
- Before a build: list what's in it and what's still open. Wait for his okay.
- Nothing from 1.0.72 goes into `fork-1.0.71`, not even a derivative.
  - Build 83 recreated two .72 changes by accident (menu bar setup at start-up, 952nd; eye-to-check gap, 951st) and the blurry, upside-down image came back. Which change causes the blur is NOT known. Both were removed (957th). Before adding anything, check it against `git diff ba8603a v1.0.72-beta`.
- Log every change in `KRIMBLE_CHANGES.md` with date, time (MST) and his words.
- Save every screenshot he sends in `docs/krimble-refs/`.
- Components do what they do. Don't invent rules nobody asked for.
- No new themes while old bugs keep coming back. George, Nov 28 2026: "When we keep having old bugs come back again and again and new ones show up we have no business creating themes." (The four themes from Nov 28 are parked on branch `themes-parked`.)
  - Nov 29 2026: George brought back Black and White and Modern on fork-1.0.71 ("The two I want to develop are black&white and modern."). Black and White is to look like the industry standard's Macintosh version 1.0 (refs 1000445726, 1000445735, 1000445749). Brimstone and Charcoal stay parked; their files are in this branch's history at e8d7f46a0b (the themes-parked branch was never pushed).
- Never restore a Krita default over a Krimble change.
- Never write "Photoshop" in public text. Say "industry standard".

- No watchers. George, Nov 29 2026: "A watcher is the wrong solution to those problems. You're not using the right solutions. Stop using watchers." Set things once (app style, palette, one-time setup); never an event filter that keeps re-applying or repainting things.
- Commits are code changes. Notes are just notes (George, Nov 29 2026).

## Design rules
- RULE SET IN STONE: never a black line under unselected tabs (George, Nov 29 2026).

See `KRIMBLE_DESIGN_RULES.md`. Color Lab is protected: change it only when he names it.

## Regression checks (required for every candidate)
- Read [`docs/KRIMBLE_REGRESSION_CHECKLIST.md`](docs/KRIMBLE_REGRESSION_CHECKLIST.md) before any UI or release change. Preserve owner-approved behavior across themes, floating/docked panels, and new builds. Verify affected prior fixes, record PASS/FAIL/NOT RUN/BLOCKED in the dev log, and keep source checks separate from on-device tests. No unapproved changes, builds or releases.
