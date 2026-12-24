# Saved KDE packages for the Android build

2026-12-24, started 5:58 AM MST. Reason: KDE's server refuses GitHub's machines (403), so the last three builds stopped before compiling (see `2026-12-24-app-switch-restarts.md`).

His words:
- 5:58 AM: "We are going to compile and cache the exact Android libraries Krimble needs, so future builds don't depend on KDE's package server."
- 6:12 AM, passing on Dot's message (a public, clearly labeled dependency release, separate from app versions, with checksums, source references and license notices; Claude uploads, Dot switches the app build): "Go ahead."

## Initial release preparation (historical)
6:19 AM MST: GitHub access in Claude's session does not allow creating releases (HTTP 403, "not permitted for this session type"). The files are finished and checked.

6:26 AM MST, "Try" (asked whether to push them to a temporary branch): pushed to `temp/deps-android-arm64-v8a-2026-12-24`, commit `5ea684e`. The big file is in three parts. The branch's README has the steps to join them, check them and create the release. Downloaded again from GitHub, joined and checked: all checksums match. Delete the branch once the release exists.

Planned tag: `deps-android-arm64-v8a-2026-12-24`. Planned files:

| File | What it is |
|---|---|
| `krimble-deps-android-arm64-v8a.tar.zst` | 62 packages (61 libraries and nasm), 223 MB packed, 1.2 GB unpacked |
| `manifest.json` | Package versions, recipe revisions, checksums |
| `SOURCES.md` | Where each source comes from |
| `licenses.tar.gz` | License texts from the sources |
| `krita-deps-management.bundle`, `krita-ci-utilities.bundle` | KDE's recipes and build scripts, full history |
| `SHA256SUMS` | Checksums of the files above |

## What was checked
- Every package file matched the SHA-256 in KDE's registry. None is newer than Nov 26, so they are the ones the last good build (Dec 20, run 50663542774) could use.
- The archives of the sources matched the checksums in the recipes.
- KDE's resolver found all 61 libraries in the saved copy with no server contact, with the patch below.
- **Not tested:** a Krimble build from these files.

## For the app build (Dot)
- Unpack into `KDECI_CACHE_PATH`. The file names are already the ones KDE's script expects (`ext_qt-master.tar`, `ext_qt-master.json`). Then run `sha256sum -c SHA256SUMS` there; that file is inside the archive.
- Set `KDECI_ALLOW_PACKAGE_OVERRIDE_BY_CACHE=1` (`setup-env.py` already does).
- That is not enough alone: `Registry.__init__` in `ci-utilities/components/Package.py` always contacts KDE. For the test, everything from the comment "Now we reach out to the remote registry..." to the end of `__init__` was replaced by `self.remoteRegistry = None`.
- KDE's GitHub mirror is good on `master`: same commits as KDE (`3e9eb8a1`, `b591f0ef`). Its default branch is old; clone with `-b master`, as the workflow does.
- `tools/ci/check_release_names.py` expects every tag to be `v1.0.N-beta`, so it will show a warning for this one. It does not stop a build.

## Still open
- Compiling the libraries ourselves. Qt's source is also on KDE's server, so it has to be copied first. The planned release holds source references, not the sources.


## 2026-12-24 — Verified dependency release and cache-only Android build

- Published the separate [Android arm64-v8a dependency prerelease](https://github.com/purdygeorgeedward-dev/Krimble/releases/tag/deps-android-arm64-v8a-2026-12-24), not an application release. Seven uploaded files match the original checksums. The compressed archive is 223,311,623 bytes; 61 libraries and nasm are preserved unmodified, with metadata and license/source references.
- Android workflow now fetches the pinned release archive and two Git bundles, checks their hard-coded SHA-256 digests, extracts and validates all 124 inner files, checks the 62-package count, and uses the exact pinned KDE recipe and utility commits. The package registry skips remote initialization explicitly in local-only mode. Missing packages fail rather than falling back to KDE. NDK r27, build number, app/signing/packaging steps remain unchanged.
- Local bootstrap test using a fixture that serves the exact verified release bytes passed shell/YAML checks, all inner hashes, both Git revision checks and offline resolution of all 62 packages (missing dependency returned no match). No Krimble build started; next authorized Android CI run verifies the full build. The independent source-compiler pipeline is a separate follow-up.
