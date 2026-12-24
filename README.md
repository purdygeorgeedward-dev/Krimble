# Temporary: files for the Krimble dependency release

Not app code. Delete this branch once the release exists.

1. Join the big file:
   `cat krimble-deps-android-arm64-v8a.tar.zst.part-* > krimble-deps-android-arm64-v8a.tar.zst`
2. Check everything: `sha256sum -c SHA256SUMS`
3. Create the release. Mark it as a pre-release, not "latest".
   - Tag: `deps-android-arm64-v8a-2026-12-24`, on branch `dot/krimble-1.0-rc`
   - Title: `Build dependencies: Android arm64-v8a (2026-12-24)`
   - Text: `RELEASE_TEXT.md`
   - Files: the joined `.tar.zst` and every file listed in `SHA256SUMS`, plus `SHA256SUMS` itself. Not the parts, this README or `RELEASE_TEXT.md`.

How the app build can use the packages: `docs/dev-log/2026-12-24-kde-dependency-packages.md` on `dot/krimble-1.0-rc`.
