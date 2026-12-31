# Krimble Linux preview build

Owner authorization: 2026-12-31 10:47–10:48 MST, after requesting both the Linux build and ARM version: “Can you do it?” / “Ok. Do it.” Linux builds are intended to remain free; donations voluntary.

- Source: cumulative Android release candidate 9 / build 116, verified code commit 4495a6f20129d4a02fe8471986db5d522175a543 and documentation head 7a508c1fabd56f7cee28a259bd493ff3af53a37c. The separate `dot/krimble-linux-build` branch preserves the entire source; no Android manifest, version code, signing, artwork, UI or payment changes.
- Native x86_64 and aarch64 (ARM64) GitHub-hosted Ubuntu 24.04 runners. This initial preview targets Linux distributions with a compatible Ubuntu 24.04-era glibc/graphics stack; older distributions and ARM desktop hardware must be checked separately. The distro's Krita source package dependency list seeds the Qt5/KF5 native build; compilation always uses this repository's Krimble source, not a prebuilt distro Krita.
- The upstream KDE AppImage scripts expect a special KDE dependency installation and carry x86-only assumptions. The new Linux-only workflow instead uses native Ubuntu packages and LinuxDeploy Qt. Version-pinned upstream AppImage packagers and runtime have architecture-specific SHA256 checks. The AppImage uses the existing approved Krimble icon, desktop launcher and no Android subscription code.
- Each architecture must compile, package, match the desired native ELF architecture, launch the exact AppImage and export a deterministic PNG with checked dimensions and pixels before uploading a downloadable AppImage, checksum, package inventory and source build information. The first two builds may require substantial native compilation. Compile cache is saved even after a timed-out build so authorized reruns can resume.
- Trigger scope: only an explicit Linux candidate workflow/script push to the new isolated branch or manual dispatch. The owner authorized this initial build, and the build-trigger commit intentionally does not carry `[skip ci]`. No Android build or public release is triggered.

## Verification status
- PASS: inspected cumulative branch/RC9 history; native CMake build target and Android-only billing compile guards; upstream AppImage packaging assumptions audited.
- PASS: official runner labels and native packages checked; fixed packaging tool versions and both architecture-specific SHA256 values measured from official release assets.
- PASS: YAML parser, Python AST and shell syntax validation.
- PENDING: native CI compile, packaging, AppImage launch, export smoke and digest.
- NOT RUN: device UI, Linux theme/tool/dock regressions, optional plugins, physical x86_64/ARM64 desktop testing, older distro compatibility. Do not mark them tested based on the build smoke.
- No public release or Play action authorized by this build request.

See the [GitHub runner reference](https://docs.github.com/en/actions/reference/runners/github-hosted-runners), [Ubuntu source package](https://packages.ubuntu.com/en/source/noble/krita), [LinuxDeploy documentation](https://github.com/linuxdeploy/linuxdeploy), [Qt plugin](https://github.com/linuxdeploy/linuxdeploy-plugin-qt) and [AppImage tooling](https://github.com/AppImage/appimagetool). For a later reproducible build, use the exact source SHA and package inventory in the result; Ubuntu security updates may change package versions.

## First native compile and portability corrections
- Run 53012771998 configured native x86_64 and ARM64, then both stopped at the same four undeclared Android/desktop-mixed UI symbols. No distributable packages were produced.
- Include the portable Qt Recent Files dialog on desktop as well as Android. Restrict Android camera action and Android-only bevel/canvas overlay installation to their existing platform-specific definitions. The Android preprocessed statements are unchanged. No desktop camera/Android sharing implementation is implied. The existing desktop UI is retained; mobile-specific bevels and overlay remain an Android feature until deliberately ported.
- Add UI source changes to the isolated Linux workflow trigger; retry both architectures. Native compilation and package smoke remain pending.

## Second compile pass
- ARM64 passed configuration and progressed beyond the prior UI errors in run 53016997036, failing in LayerBox.cpp:407 because its Android-only long-press input filter had an unguarded constructor call. Guard that call consistently, leaving desktop combo-box click handling intact and Android unchanged.
- Compile all independent Ninja targets following a failure (`-k 0`) so additional desktop errors surface together; any error still blocks installation and package upload. Trigger isolated Linux CI for plugin changes also. Both architectures will build the same revision; the prior run is not cancelled.

## Native compile successes; package dependency correction
- Run 53020790961 (#4) compiled and installed the complete current Krimble source successfully on both x86_64 and ARM64. Both compiler caches were preserved. Verified tool hashes passed on both runners.
- Packaging failed in linuxdeploy-plugin-qt because Ubuntu's separately packaged Qt Multimedia runtime plugins were absent despite the link libraries being present. Install the native `libqt5multimedia5-plugins`, QML multimedia and GStreamer base packages explicitly and verify the real mediaservice directory at dependency setup, not by creating an empty fake directory. Both architectures have these packages in Ubuntu Noble: https://packages.ubuntu.com/noble/libqt5multimedia5-plugins and https://packages.ubuntu.com/noble/qml-module-qtmultimedia.
- Exclude Python development-only relocatable `.o` and static `.a` files from the runtime bundle so LinuxDeploy does not try to apply patchelf to them. Keep Python runtime and its dynamically linked extension modules. No application source, Android behavior or art changes. Full runtime/package checks remain required.
