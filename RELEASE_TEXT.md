**Build files, not an app release.** To install Krimble, use an app release instead.

These are the 61 Android arm64-v8a libraries, plus the build tool nasm, that Krimble Photo Editor Pro is built with. KDE built them for Krita. They are saved here, unmodified, so that Krimble builds don't depend on KDE's package server.

**Files**

- `krimble-deps-android-arm64-v8a.tar.zst`: the 62 packages (1.2 GB unpacked), with checksums inside
- `manifest.json`: package versions, recipe revisions and checksums
- `SOURCES.md`: where the source of each package comes from
- `licenses.tar.gz`: the license texts, in a folder per package
- `krita-deps-management.bundle` and `krita-ci-utilities.bundle`: KDE's recipes, patches and build scripts (git bundles)
- `SHA256SUMS`: checksums of the files above

**Licenses**

Each package keeps its own license, including LGPL and GPL. See `licenses.tar.gz` and `SOURCES.md`.

Original packages: [KDE's package registry](https://invent.kde.org/teams/ci-artifacts/krita-android-arm64-v8a/-/packages)
