#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Native GitHub runner Linux preview; no Android signing, billing or publishing.
set -euo pipefail
arch="${KRIMBLE_LINUX_ARCH:-$(uname -m)}"
test "$arch" = "$(uname -m)"
case "$arch" in x86_64|aarch64) ;; *) echo "Unsupported architecture: $arch" >&2; exit 2;; esac
root="${KRIMBLE_BUILD_ROOT:?Set KRIMBLE_BUILD_ROOT to a dedicated build directory}"
src="$(cd "$(dirname "$0")/../../.." && pwd -P)"
mkdir -p "$root"/{logs,tools,out}
build="$root/build"
appdir="$root/AppDir"
export LC_ALL=C.UTF-8
export CCACHE_DIR="${CCACHE_DIR:-$root/ccache}"
export CCACHE_MAXSIZE="${CCACHE_MAXSIZE:-3G}"
export CCACHE_COMPRESS="${CCACHE_COMPRESS:-1}"
download() {
    local file="$1" url="$2" sha="$3"
    if ! (cd "$root/tools" && printf '%s  %s\n' "$sha" "$file" | sha256sum -c - >/dev/null 2>&1); then
        curl -fL --retry 3 --connect-timeout 20 "$url" -o "$root/tools/$file"
    fi
    (cd "$root/tools" && printf '%s  %s\n' "$sha" "$file" | sha256sum -c -)
    chmod +x "$root/tools/$file"
}
case "${1:-}" in
dependencies)
    export DEBIAN_FRONTEND=noninteractive
    # Ubuntu's own Krita build dependencies cover Qt5/KF5, native image
    # codecs, color management, text shaping, multimedia and Python.
    if [ -f /etc/apt/sources.list.d/ubuntu.sources ]; then
        sudo sed -i -E 's/^Types: deb$/Types: deb deb-src/' /etc/apt/sources.list.d/ubuntu.sources
    else
        echo "Expected official Ubuntu deb822 package source" >&2
        exit 1
    fi
    sudo apt-get update
    sudo apt-get build-dep -y krita
    sudo apt-get install -y --no-install-recommends \
      cmake ninja-build ccache build-essential pkg-config git curl rsync patchelf \
      desktop-file-utils file unzip shared-mime-info xvfb xauth dbus-x11 \
      libimmer-dev libzug-dev liblager-dev libunibreak-dev libxsimd-dev \
      qtbase5-private-dev qtdeclarative5-private-dev libqt5opengl5-dev \
      libqt5svg5-dev libqt5x11extras5-dev qttools5-dev qttools5-dev-tools \
      qtquickcontrols2-5-dev qml-module-qtquick2 qml-module-qtquick-controls \
      qml-module-qtquick-controls2 qml-module-qtquick-layouts \
      qml-module-qtquick-window2 qml-module-qtgraphicaleffects \
      libqt5multimedia5-plugins qml-module-qtmultimedia gstreamer1.0-plugins-base \
      libgl1-mesa-dri libxcb-xinerama0 libxkbcommon-x11-0 \
      python3-pyqt5 python3-pyqt5.qtsvg python3-pyqt5.qtmultimedia python3-pil
    # QtMultimedia links without its separately packaged runtime plugins;
    # linuxdeploy-plugin-qt requires the actual native mediaservice directory.
    test -d "$(/usr/lib/qt5/bin/qmake -query QT_INSTALL_PLUGINS)/mediaservice"
    sudo apt-get clean
    dpkg-query -W -f='${binary:Package}\t${Version}\n' > "$root/logs/ubuntu-packages.tsv"
    ;;
configure)
    # Preserve the cumulative implementation and desktop features supported
    # by the native distro dependencies.
    cmake -S "$src" -B "$build" -G Ninja \
      -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr \
      -DCMAKE_INSTALL_LIBDIR=lib -DKDE_INSTALL_LIBDIR=lib \
      -DKDE_INSTALL_USE_QT_SYS_PATHS=OFF \
      -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
      -DBUILD_WITH_QT6=OFF -DBUILD_TESTING=OFF -DKRITA_ENABLE_PCH=OFF \
      -DHIDE_SAFE_ASSERTS=ON -DFOUNDATION_BUILD=ON -DENABLE_UPDATERS=OFF -DBRANDING=Next
    cp "$build/CMakeCache.txt" "$root/logs/CMakeCache.txt"
    ;;
build)
    jobs="$(nproc)"
    if [ "$jobs" -gt 4 ]; then jobs=4; fi
    # Continue independent Ninja targets after a failure to reveal desktop
    # portability errors in one pass; nonzero status still blocks packaging.
    cmake --build "$build" --parallel "$jobs" -- -k 0
    DESTDIR="$appdir" cmake --install "$build" --strip
    test -x "$appdir/usr/bin/krita"
    ccache -s
    ;;
package)
    test -x "$appdir/usr/bin/krita"
    case "$arch" in
        x86_64)
            deploy_sha=c20cd71e3a4e3b80c3483cef793cda3f4e990aca14014d23c544ca3ce1270b4d
            qt_sha=15106be885c1c48a021198e7e1e9a48ce9d02a86dd0a1848f00bdbf3c1c92724
            tool_sha=ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0
            runtime_sha=2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d ;;
        aarch64)
            deploy_sha=620095110d693282b8ebeb244a95b5e911cf8f65f76c88b4b47d16ae6346fcff
            qt_sha=bf1c24aff6d749b5cf423afad6f15abd4440f81dec1aab95706b25f6667cdcf1
            tool_sha=f0837e7448a0c1e4e650a93bb3e85802546e60654ef287576f46c71c126a9158
            runtime_sha=00cbdfcf917cc6c0ff6d3347d59e0ca1f7f45a6df1a428a0d6d8a78664d87444 ;;
    esac
    deploy="linuxdeploy-$arch.AppImage"
    qt="linuxdeploy-plugin-qt-$arch.AppImage"
    tool="appimagetool-$arch.AppImage"
    runtime="runtime-$arch"
    download "$deploy" "https://github.com/linuxdeploy/linuxdeploy/releases/download/1-alpha-20251107-1/$deploy" "$deploy_sha"
    download "$qt" "https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/1-alpha-20250213-1/$qt" "$qt_sha"
    download "$tool" "https://github.com/AppImage/appimagetool/releases/download/1.9.1/$tool" "$tool_sha"
    download "$runtime" "https://github.com/AppImage/type2-runtime/releases/download/20251108/$runtime" "$runtime_sha"
    export PATH="$root/tools:$PATH"
    export APPIMAGE_EXTRACT_AND_RUN=1
    export QMAKE=/usr/lib/qt5/bin/qmake
    export QML_SOURCES_PATHS="$src/qmlmodules"
    # Keep Krimble branding and the supplied existing icon.
    desktop="$appdir/usr/share/applications/org.krimble.desktop"
    icon="$appdir/usr/share/icons/hicolor/256x256/apps/krimble.png"
    install -D -m 644 "$src/krita/pics/branding/Next/256-apps-krita.png" "$icon"
    cat > "$desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Krimble Photo Editor Pro
GenericName=Photo Editor
Comment=Edit, retouch and compose images with Krimble
Exec=krita %F
Icon=krimble
Terminal=false
Categories=Graphics;2DGraphics;RasterGraphics;
MimeType=image/png;image/jpeg;image/tiff;image/webp;application/x-krita;image/openraster;
StartupNotify=true
DESKTOP
    desktop-file-validate "$desktop"
    # Avoid packaging the upstream launcher as a second app. Internal
    # executable and application resource IDs remain unchanged.
    rm -f "$appdir/usr/share/applications/org.kde.krita.desktop"
    if find "$appdir/usr" -type f -name 'krita.so' -path '*python*' -print -quit | grep -q .; then
        python_ver="$(/usr/bin/python3 -c 'import sys;print(f"python{sys.version_info.major}.{sys.version_info.minor}")')"
        mkdir -p "$appdir/usr/lib/$python_ver" "$appdir/usr/lib/python3/dist-packages"
        rsync -a --exclude='__pycache__' --exclude='*.pyc' --exclude='*.o' --exclude='*.a' "/usr/lib/$python_ver/" "$appdir/usr/lib/$python_ver/"
        rsync -a /usr/lib/python3/dist-packages/PyQt5/ "$appdir/usr/lib/python3/dist-packages/PyQt5/"
        mkdir -p "$appdir/apprun-hooks"
        cat > "$appdir/apprun-hooks/krimble-python.sh" <<'PYTHONHOOK'
export PYTHONHOME="$APPDIR/usr"
export PYTHONPATH="$APPDIR/usr/lib/python3/dist-packages${PYTHONPATH:+:$PYTHONPATH}"
PYTHONHOOK
        chmod +x "$appdir/apprun-hooks/krimble-python.sh"
    fi
    if [ -d /usr/share/kf5 ]; then rsync -a /usr/share/kf5/ "$appdir/usr/share/kf5/"; fi
    if [ -d /usr/share/mime ]; then rsync -a /usr/share/mime/ "$appdir/usr/share/mime/"; fi
    for datadir in /usr/share/mlt-7 /usr/share/mlt; do
        if [ -d "$datadir" ]; then rsync -a "$datadir" "$appdir/usr/share/"; fi
    done
    triplet="$(gcc -dumpmachine)"
    for libdir in "/usr/lib/$triplet/mlt-7" "/usr/lib/$triplet/mlt"; do
        if [ -d "$libdir" ]; then rsync -a "$libdir" "$appdir/usr/lib/"; fi
    done
    export LD_LIBRARY_PATH="$appdir/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
    "$root/tools/$deploy" --appdir "$appdir" \
      --executable "$appdir/usr/bin/krita" --desktop-file "$desktop" \
      --icon-file "$icon" --plugin qt
    test -x "$appdir/AppRun"
    # linuxdeploy sets RUNPATH to $ORIGIN on dynamically loaded plugins.
    # Those plugins live below usr/lib, so explicitly expose the bundled
    # libraries at runtime, including paint engines and text/tool plugins.
    mv "$appdir/AppRun" "$appdir/AppRun.linuxdeploy"
    cat > "$appdir/AppRun" <<'KRIMBLE_RUN'
#!/usr/bin/env bash
set -e
here="$(cd "$(dirname "$0")" && pwd -P)"
export APPDIR="$here"
export LD_LIBRARY_PATH="$here/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$here/AppRun.linuxdeploy" "$@"
KRIMBLE_RUN
    chmod +x "$appdir/AppRun"
    # Verify every installed Krita plugin resolves its native dependencies.
    while IFS= read -r -d '' plugin; do
        if ! ldd "$plugin" > "$root/logs/plugin-ldd-last.txt" 2>&1 || grep -q 'not found' "$root/logs/plugin-ldd-last.txt"; then
            printf 'Unresolved plugin dependencies: %s\n' "$plugin" >&2
            cat "$root/logs/plugin-ldd-last.txt" >&2
            exit 1
        fi
    done < <(find "$appdir/usr/lib/kritaplugins" -type f -name '*.so' -print0)
    notice="$appdir/usr/share/doc/krimble"
    mkdir -p "$notice/ubuntu-copyright"
    git -C "$src" rev-parse HEAD > "$notice/source-commit.txt"
    printf 'Source: https://github.com/purdygeorgeedward-dev/Krimble/tree/%s\n' "$(cat "$notice/source-commit.txt")" > "$notice/source.txt"
    if [ -d "$src/LICENSES" ]; then cp -a "$src/LICENSES" "$notice/"; fi
    if [ -f "$src/LICENSE" ]; then cp -a "$src/LICENSE" "$notice/"; fi
    cp "$root/logs/ubuntu-packages.tsv" "$notice/packages.tsv"
    for copyright in /usr/share/doc/*/copyright; do
        [ -f "$copyright" ] || continue
        pkg="$(basename "$(dirname "$copyright")")"
        cp -L "$copyright" "$notice/ubuntu-copyright/$pkg"
    done
    sha="$(git -C "$src" rev-parse --short=12 HEAD)"
    number="$(sed -nE 's/^ *def krimbleBuildNumber *= *([0-9]+).*/\1/p' "$src/packaging/android/apk/build.gradle" | tail -1)"
    test "$number" = 116
    export ARCH="$arch" VERSION="1.0.0-rc9-linux-$number"
    name="Krimble-1.0.0-RC9-build$number-$sha-linux-$arch.AppImage"
    unset LD_LIBRARY_PATH
    "$root/tools/$tool" --runtime-file "$root/tools/$runtime" "$appdir" "$root/out/$name"
    test -s "$root/out/$name"
    chmod +x "$root/out/$name"
    file "$root/out/$name" | tee "$root/logs/appimage-file.txt"
    readelf -h "$root/out/$name" | tee "$root/logs/appimage-elf.txt"
    case "$arch" in x86_64) grep -q 'Advanced Micro Devices X86-64' "$root/logs/appimage-elf.txt";;
        aarch64) grep -q 'AArch64' "$root/logs/appimage-elf.txt";; esac
    printf '%s\n' "$name" > "$root/logs/appimage-name.txt"
    ;;
smoke)
    name="$(cat "$root/logs/appimage-name.txt")"
    appimage="$root/out/$name"
    test -x "$appimage"
    tmp="$root/smoke"
    mkdir -p "$tmp"/{home,config,data,cache,runtime}
    chmod 700 "$tmp/runtime"
    export HOME="$tmp/home" XDG_CONFIG_HOME="$tmp/config" XDG_DATA_HOME="$tmp/data"
    export XDG_CACHE_HOME="$tmp/cache" XDG_RUNTIME_DIR="$tmp/runtime"
    export QT_QPA_PLATFORM=xcb LIBGL_ALWAYS_SOFTWARE=1
    export APPIMAGE_EXTRACT_AND_RUN=1
    timeout 180 xvfb-run -a -s '-screen 0 1280x800x24' "$appimage" --version \
        | tee "$root/logs/krimble-version.txt"
    python3 "$src/packaging/linux/appimage/krimble-smoke.py" create "$tmp/input.png"
    timeout 240 xvfb-run -a -s '-screen 0 1280x800x24' dbus-run-session -- \
        "$appimage" --nosplash --export --export-filename "$tmp/output.png" "$tmp/input.png" 2>&1 \
        | tee "$root/logs/native-export.log"
    # Successful PNG export alone does not prove paint/text tools loaded.
    if grep -Eiq 'Loading plugin .*failed|Cannot load library|cannot open shared object file' "$root/logs/native-export.log"; then
        echo "Native AppImage plugin load failed" >&2
        exit 1
    fi
    python3 "$src/packaging/linux/appimage/krimble-smoke.py" verify "$tmp/output.png"
    ( cd "$root/out"; sha256sum "$name" > "$name.sha256" )
    cp "$root/logs/ubuntu-packages.tsv" "$root/out/"
    printf 'Native architecture: %s\nUbuntu runner: 24.04\nSource commit: %s\nSmoke test: AppImage --version, open and export PNG (32x24), passed\n' \
      "$arch" "$(git -C "$src" rev-parse HEAD)" > "$root/out/BUILD-INFO.txt"
    printf 'Verified native package: %s\n' "$name"
    ;;
*)
    echo 'Usage: krimble-ci.sh dependencies|configure|build|package|smoke' >&2
    exit 2 ;;
esac
