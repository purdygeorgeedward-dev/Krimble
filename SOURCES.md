# Sources and licenses

62 packages for Krimble Photo Editor Pro on Android arm64-v8a: 61 libraries and the build tool nasm. KDE built them for Krita. They are unmodified copies from [KDE's package registry](https://invent.kde.org/teams/ci-artifacts/krita-android-arm64-v8a/-/packages), taken December 24, 2026.

KDE built each package with the recipe `ext_<name>/` in [krita-deps-management](https://invent.kde.org/packaging/krita-deps-management) at the revision listed. The recipe holds the build options and KDE's patches. The full recipe history is in `krita-deps-management.bundle` (`git clone krita-deps-management.bundle -b master`). [KDE's GitHub mirror](https://github.com/KDE/krita-deps-management/tree/master) has it too.

License texts from each source are in `licenses.tar.gz`, in a folder per package. The source archives were downloaded on December 24, 2026, and matched the checksum in KDE's recipe. For Qt, only the revisions and license files were fetched.

## ext_boost

- Package version: `master-1789741036`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Build script source: https://github.com/moritz-wundke/Boost-for-Android/archive/6dcf8c41657d2e5829253009137302a576a174cb.tar.gz
  - `SHA256=ebdab9383a15e21c0e0829c6c483276f5d04c8f0612227021713c4f761594a95`
- Source: https://archives.boost.io/release/1.90.0/source/boost_1_90_0.tar.bz2
  - `SHA256=49551aff3b22cbc5c5a9ed3dbc92f0e23ea50a0f7325b0d198b705e8ee3fc305`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Add-support-for-NDK-27.X-and-30.0.patch`, `run-b2-with-destdir.cmake`

## ext_brotli

- Package version: `master-1793012708`
- Recipe revision: `f89fd3d3eb531b8fd314903b81d8d091ba7935c3`
- Source: https://github.com/google/brotli/archive/v1.2.1.tar.gz
  - `SHA256=98d35d11a78dc453aebb7d10c3748f3f73ff78c8267c0dc697b8631f67bf7e8f`

## ext_eigen3

- Package version: `master-1789741052`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://gitlab.com/libeigen/eigen/-/archive/5.0.1/eigen-5.0.1.tar.gz
  - `SHA256=e9c326dc8c05cd1e044c71f30f1b2e34a6161a3b6ecf445d56b53ff1669e3dec`

## ext_exiv2

- Package version: `master-1793012743`
- Recipe revision: `f89fd3d3eb531b8fd314903b81d8d091ba7935c3`
- Source: https://github.com/Exiv2/exiv2/archive/refs/tags/v0.28.8.tar.gz
  - `SHA256=ea51b0609f58a9afa063b60daa1539948b62247721e154f4fff0ad3aec9f9756`
- KDE's patches and extra files: `.kde-ci.yml`

## ext_expat

- Package version: `master-1789741060`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/libexpat/libexpat/releases/download/R_2_7_5/expat-2.7.5.tar.xz
  - `SHA256=1032dfef4ff17f70464827daa28369b20f6584d108bc36f17ab1676e1edd2f91`

## ext_extra_cmake_modules

- Package version: `master-1789741062`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://download.kde.org/stable/frameworks/5.101/extra-cmake-modules-5.101.0.tar.xz
  - `SHA256=8c4c561310db587d390a6c84afc97e1addbaddd73b9d7a4c7309c5da9b9bc8f2`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-ANDROID-Find-dependencies-of-manually-specified-libr.patch`, `0001-Android-Skip-setting-up-fastlane.patch`, `0001-Fix-QML-modules-being-rebuilt-all-the-time.patch`, `0002-Android-Recursively-find-dependency-of-dependencies.patch`, `0003-Revert-Use-BIN_INSTALL_DIR-data-for-DATAROOTDIR-on-W.patch`

## ext_ffmpeg

- Package version: `master-1789742637`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://gitlab.freedesktop.org/gstreamer/meson-ports/ffmpeg.git at `1834eb471506fe3f6296aa844825ac317e51bd5b`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Add-an-option-to-disable-UB-in-av_uninit.patch`, `0002-Add-options-for-SSP-and-CFGuard.patch`, `0007-Switch-deps-of-QSV-codecs-to-libvpl-instead-of-libmf.patch`, `0009-Fix-VP9-hw-accelerated-encoder-with-libvpl.patch`, `0010-Fix-version-file-generation-in-version.py.patch`, `0011-Fix-build-with-Dvaapi-disabled.patch`, `0012-Fix-makedef.py-to-generate-correct-files-on-Linux.patch`, `0013-Fix-includes-for-the-optional-avcodec-sources.patch`, `0014-Do-not-require-gzip-binary-to-build-zlib-support.patch`, `0001-Copy-over-some-macros-from-libavutil-version.h.patch`, `0001-Disable-ebp_available-on-android.patch`

## ext_fftw3

- Package version: `master-1789741078`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://fftw.org/fftw-3.3.10.tar.gz
  - `SHA256=56c932549852cddcfafdab3820b0200c7742675be92179e59e6215b340e26467`
- KDE's patches and extra files: `.kde-ci.yml`, `cmake4.patch`, `patch_mingw.patch`

## ext_flac

- Package version: `master-1789741837`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/xiph/flac.git at `1.5.0`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Revert-CMake-disable-fseeko-on-32-bit-Android-before.patch`

## ext_fontconfig

- Package version: `master-1789742650`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://www.freedesktop.org/software/fontconfig/release/fontconfig-2.16.0.tar.xz
  - `SHA256=6a33dc555cc9ba8b10caf7695878ef134eeb36d0af366041f639b1da9b6ed220`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Always-find-files-when-using-DESTDIR.patch`, `0001-Do-not-create-symlinks.patch`

## ext_freetype

- Package version: `master-1789741893`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://downloads.sourceforge.net/project/freetype/freetype2/2.14.3/freetype-2.14.3.tar.xz
  - `SHA256=36bc4f1cc413335368ee656c42afca65c5a3987e8768cc28cf11ba775e785a5f`
- Source: https://github.com/harfbuzz/harfbuzz/releases/download/12.3.2/harfbuzz-12.3.2.tar.xz
  - `SHA256=6f6db164359a2da5a84ef826615b448b33e6306067ad829d85d5b0bf936f1bb8`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-freetype-Fix-pkgconfig-files-to-be-relocatable.patch`, `0001-harfbuzz-Add-global-include-prefix-to-the-list-of-pk.patch`

## ext_fribidi

- Package version: `master-1789741084`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/fribidi/fribidi/releases/download/v1.0.16/fribidi-1.0.16.tar.xz
  - `SHA256=1b1cde5b235d40479e91be2f0e88a309e3214c8ab470ec8a2744d82a5a9ea05c`

## ext_gettext

- Package version: `master-1789741694`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://files.kde.org/krita/build/dependencies/gettext-0.21.tar.xz
  - `MD5=40996bbaf7d1356d3c22e33a8b255b31`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Fix-libgettextpo-linking-on-macOS.patch`, `0001-Fix-macro-definitions.patch`, `0002-Fix-uwp-build.patch`, `0003-Fix-win-unicode-paths.patch`, `0004-vcpkg-CMake-toolchain.patch`, `0005-win-Fix-missing-declarations-from-wchar.h.patch`, `0006-Fix-exporting-symbols-from-intl.dll.patch`, `0007-Add-libintl_setlocate-to-the-list-of-things-we-build.patch`

## ext_giflib

- Package version: `master-1789741088`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://sourceforge.net/projects/giflib/files/giflib-5.x/giflib-5.2.1.tar.gz/download
  - `MD5=6f03aee4ebe54ac2cc1ab3e4b0a049e5`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Add-vcpkg-CMake-toolchain.patch`

## ext_gsl

- Package version: `master-1789741118`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/ampl/gsl/archive/fb0cfbc82b5e9e4d22444efce9241924f4aefb83.zip
  - `SHA256=516d8b529c6ba89d6937b32161d11d66a34b84dbf8cafdb628425731c1a5048e`
- KDE's patches and extra files: `.kde-ci.yml`, `gsl-2.3_clang12.patch`

## ext_highway

- Package version: `master-1789741175`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/google/highway/archive/refs/tags/1.3.0.tar.gz
  - `SHA256=07b3c1ba2c1096878a85a31a5b9b3757427af963b1141ca904db2f9f4afe0bc2`

## ext_icu

- Package version: `master-1789741298`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Build files: https://wrapdb.mesonbuild.com/v2/icu_72.1-2/get_patch
  - `SHA256=60451c5db7a25d2cb0ada6e216ba528fbd39839e80a01cb018c548a0afb2bf83`
- Source: https://github.com/unicode-org/icu/releases/download/release-72-1/icu4c-72_1-src.tgz
  - `SHA256=a2d2d38217092a7ed56635e34467f92f976b370e20182ad325edea6681a71d68`
- KDE's patches and extra files: `.kde-ci.yml`, `0002-MinGW-support-from-MSYS.patch`, `0003-Windows-enable-C-code-generation-with-overridden-ent.patch`, `0004-toolutil-Fix-crash-when-trying-to-generate-MinGW-ass.patch`, `0005-toolutil-Fix-MASM-generation-for-x86-64-and-ARM64.patch`, `0006-toolutil-Add-NASM-generator.patch`, `0007-meson-Use-NASM-to-work-around-MSVC-compiler-performa.patch`, `0008-meson-Work-around-Meson-linking-bug-when-there-s-no-.patch`, `0009-meson-Enable-icudata-for-MSVC.patch`, `0010-meson-Work-around-windeployqt-expecting-no-ICU-prefi.patch`

## ext_imath

- Package version: `master-1789741305`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/AcademySoftwareFoundation/Imath/releases/download/v3.2.2/Imath-3.2.2.tar.gz
  - `SHA256=0f5a783b424f374e6f27ec8b0c73130e89b08814ac8fa2e84fd7fe0b05862c53`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Replace-delete-with-SFINAE-for-invalid-Vec-integer-m.patch`, `0002-Force-C-standard-to-be-C-17.patch`

## ext_immer

- Package version: `master-1789741309`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/arximboldi/immer/archive/refs/tags/v0.9.1.tar.gz
  - `SHA256=b18b92ba60ec3186dc36ef671d3c2ae542cbb63eb6dc0e258476c6111a67c971`

## ext_jpeg

- Package version: `master-1789741321`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/libjpeg-turbo/libjpeg-turbo/archive/refs/tags/3.1.4.1.tar.gz
  - `SHA256=a7da42b640377c2a9a9665e2c4b0ea60cd5599afb48c2521e6df0c9dc9d15a25`

## ext_jpegxl

- Package version: `master-1794826561`
- Recipe revision: `de99ddce916c900753a24351afdb50d28a9ec214`
- Source: https://github.com/libjxl/libjxl/archive/refs/tags/v0.11.2.tar.gz
  - `SHA256=ab38928f7f6248e2a98cc184956021acb927b16a0dee71b4d260dc040a4320ea`
- KDE's patches and extra files: `.kde-ci.yml`

## ext_json_c

- Package version: `master-1789741328`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/json-c/json-c/archive/refs/tags/json-c-0.18-20240915.zip
  - `SHA256=eb023faa92d2f2f8f7f28e1a4db0322a47363a89d9fed376b997781e1bc7ecce`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Update-to-cmake-4.patch`

## ext_karchive

- Package version: `master-1789742657`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://download.kde.org/stable/frameworks/5.101/karchive-5.101.0.tar.xz
  - `SHA256=58bcb6c61bc4a3fe48a0cbeaf392d42b6b8d33e1bc4c51faf24db0912ecfa9b0`
- KDE's patches and extra files: `.kde-ci.yml`

## ext_kcompletion

- Package version: `master-1789742887`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://download.kde.org/stable/frameworks/5.101/kcompletion-5.101.0.tar.xz
  - `SHA256=d80f6fbe23285f9f914ed67ffd2a825d36850c086121666bbb62257126553f30`
- KDE's patches and extra files: `.kde-ci.yml`

## ext_kconfig

- Package version: `master-1789742685`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://download.kde.org/stable/frameworks/5.101/kconfig-5.101.0.tar.xz
  - `SHA256=ca747e485756e6d65e4eed85d1187c80b7facc958f379a68fbe862f068cb5383`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Android-Fix-a-bug-where-new-file-wouldn-t-be-created.patch`, `0001-Patch-kconfig-to-save-the-config-to-AppConfigLocatio.patch`, `0002-Work-around-CMake-multi-config-generators.patch`

## ext_kcoreaddons

- Package version: `master-1789742705`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://download.kde.org/stable/frameworks/5.101/kcoreaddons-5.101.0.tar.xz
  - `SHA256=77b64fc17f7ebbbd53bbb3614b4c3c73a0a9b21607e96e6abb2823ef1972b72a`
- KDE's patches and extra files: `.kde-ci.yml`

## ext_kguiaddons

- Package version: `master-1789742717`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://download.kde.org/stable/frameworks/5.101/kguiaddons-5.101.0.tar.xz
  - `SHA256=9894e4193b3cb7b4ed5e3a591cf12043fb87683b09db77e465aa4453c7c757b7`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-geo-scheme-handler-Don-t-make-it-into-a-bundle-i.patch`

## ext_ki18n

- Package version: `master-1789742735`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://download.kde.org/stable/frameworks/5.101/ki18n-5.101.0.tar.xz
  - `SHA256=bf1530be9279d476c0531988eeb1c032e208f6010c8f00880bb5d694229fef65`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-ki18n-fix-loading-catalogs-with-patched-gettext.patch`, `0002-Ensure-langenv-string-is-null-terminated.patch`, `0003-Patch-the-location-where-ki18n-looks-for-catalogs.patch`

## ext_kimageformats

- Package version: `master-1789742750`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://download.kde.org/stable/frameworks/5.101/kimageformats-5.101.0.tar.xz
  - `SHA256=ae19b07141fdf977035e6decc50fa45855c0e635f57333a2443d3c24464c625f`
- KDE's patches and extra files: `.kde-ci.yml`

## ext_kitemmodels

- Package version: `master-1789742764`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://download.kde.org/stable/frameworks/5.101/kitemmodels-5.101.0.tar.xz
  - `SHA256=5aaee068a8d0c85dfc50c5ade2c5eb913c5936f68e902c302c36bbc2ac70f426`
- KDE's patches and extra files: `.kde-ci.yml`

## ext_kitemviews

- Package version: `master-1789742780`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://download.kde.org/stable/frameworks/5.101/kitemviews-5.101.0.tar.xz
  - `SHA256=aca259eeff2dde1434cdf3ff3d979e9b17dd55bad15dd7341f92700cf8418fb1`
- KDE's patches and extra files: `.kde-ci.yml`

## ext_kwidgetsaddons

- Package version: `master-1789742802`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://download.kde.org/stable/frameworks/5.101/kwidgetsaddons-5.101.0.tar.xz
  - `SHA256=78913d3303e94329db964bf072b9e565bd582fbbd026310dce6e994c8d083823`
- KDE's patches and extra files: `.kde-ci.yml`

## ext_kwindowsystem

- Package version: `master-1789742817`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://download.kde.org/stable/frameworks/5.101/kwindowsystem-5.101.0.tar.xz
  - `SHA256=ef6b9e733e320be63a4557da0453b1a8ea81519e01c1737eff69b66401302eb8`
- KDE's patches and extra files: `.kde-ci.yml`

## ext_lager

- Package version: `master-1789741808`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/dimula73/lager.git at `0b6ab3e0e880bc36be5da4984d768fde03b7cf19`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Correctly-use-global-namespace-to-resolve-lager-deta.patch`, `0002-Fix-attempt-to-use-final-specifier-with-a-non-virtua.patch`

## ext_lame

- Package version: `master-1789741404`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Build files: https://wrapdb.mesonbuild.com/v2/lame_3.100-11/get_patch
  - `SHA256=2cf0d047bfa5d444d5a13b85816d05895e587f61cdf9ee49a7fc40fe360ded0d`
- Source: https://sourceforge.net/projects/lame/files/lame/3.100/lame-3.100.tar.gz
  - `SHA256=ddfe36cab873794038ae2c1210557ad34857a4b6bdc515785d1da9e175b1da1e`
- KDE's patches and extra files: `.kde-ci.yml`, `0002-lame-Install-pkg-config-file.patch`

## ext_lcms2

- Package version: `master-1794826482`
- Recipe revision: `de99ddce916c900753a24351afdb50d28a9ec214`
- Source: https://github.com/mm2/Little-CMS/releases/download/lcms2.20/lcms2-2.20.tar.gz
  - `SHA256=18ff5504fa9cc8a2b1f3591180d90ead16c8a2ea78e530523b46eab70e1ca6b9`
- KDE's patches and extra files: `.kde-ci.yml`, `0003-Revert-Fix-LUT-based-optimization-on-8-bits.patch`

## ext_libaom

- Package version: `master-1789741508`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://storage.googleapis.com/aom-releases/libaom-3.13.3.tar.gz
  - `SHA256=446a4ae9741cb8f3eeb98c949d25f91b48cb2b8569cae975c4b737392e9024fc`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-cdef-Disable-MSVC-optimizations-for-filter_block.patch`, `android-cpu-features.patch`

## ext_libintl-lite

- Package version: `master-1789741700`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/j-jorge/libintl-lite.git at `edbb3064b2ee7ed42ffc5a4b9e0b8c3616d54cbf`

## ext_libogg

- Package version: `master-1789741409`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: http://downloads.xiph.org/releases/ogg/libogg-1.3.6.tar.gz
  - `SHA256=83e6704730683d004d20e21b8f7f55dcb3383cdf84c0daedf30bde175f774638`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-libogg-Fix-library-filename-on-Windows.patch`

## ext_libtheora

- Package version: `master-1789741847`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Build files: https://wrapdb.mesonbuild.com/v2/theora_1.2.0-1/get_patch
  - `SHA256=26294df5433e9d1fad87f1be13611578142e98bbf98549d4a6784527706d86e4`
- Source: https://gitlab.xiph.org/xiph/theora.git at `v1.2.0`
- KDE's patches and extra files: `.kde-ci.yml`, `0011-theora-Add-Arm-support.patch`

## ext_libunwindstack-ndk

- Package version: `master-1789741710`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/getsentry/libunwindstack-ndk.git at `284202fb1e42dbeba6598e26ced2e1ec404eecd1`
- KDE's patches and extra files: `0001-Add-install-property-and-cmake-config-file.patch`

## ext_libvorbis

- Package version: `master-1789741414`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: http://downloads.xiph.org/releases/vorbis/libvorbis-1.3.7.tar.xz
  - `SHA256=b33cc4934322bcbf6efcbacf49e3ca01aadbea4114ec9589d1b1e9d20f72954b`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Fix-empty-LIBRARY-tag-in-.def-files.patch`, `0002-Update-to-cmake-4.patch`

## ext_mlt

- Package version: `master-1789742832`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/mltframework/mlt/releases/download/v7.38.0/mlt-7.38.0.tar.gz
  - `SHA256=b8f0a23c89e9250edc5038d745537c382367bf2ad3dad5d5c7cd13b0fe1c4144`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-MacOS-allow-finding-plugins-outside-bundles.patch`, `0002-MLT-check-pointers-before-dereferencing.patch`, `0003-Fix-installing-melt-manpage-when-DESTDIR-is-active.patch`, `0004-Android-Add-an-option-to-skip-non-plugins-in-reposit.patch`, `0011-android-Fix-export-table-for-FILE-arguments-with-NDK.patch`, `0013-Remove-dependency-on-libavdevice.patch`, `0014-Revert-Fix-build-on-msys2-mingw64.patch`, `0015-win-Don-t-build-an-own-version-nanosleep-when-not-ne.patch`

## ext_mypaint

- Package version: `master-1789741336`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/mypaint/libmypaint/releases/download/v1.6.1/libmypaint-1.6.1.tar.xz
  - `SHA256=741754f293f6b7668f941506da07cd7725629a793108bb31633fb6c3eae5315f`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Add-cmake-build-system.patch`, `0002-cmake-library-versioning-info-for-pkg-config.patch`, `0003-cmake-library-versioning-info-for-CMake-itself.patch`, `0004-cmake-Fix-relative-paths.patch`, `0005-Export-all-symbols.patch`, `0006-Update-to-cmake-4.patch`

## ext_nasm

- Package version: `master-1789740929`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://files.kde.org/krita/build/dependencies/nasm-2.16.03.tar.gz
  - `SHA256=5bc940dd8a4245686976a8f7e96ba9340a0915f2d5b88356874890e207bdb581`
- KDE's patches and extra files: `0001-Disable-installing-man-pages-which-are-not-built.patch`

## ext_openexr

- Package version: `master-1789741371`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/AcademySoftwareFoundation/openexr/releases/download/v3.4.10/openexr-3.4.10.tar.gz
  - `SHA256=2e054a8f5030c25d1585cbfa537feaaf86d69388b75c00d96c3a91f676e88cbe`
- KDE's patches and extra files: `.kde-ci.yml`

## ext_openh264

- Package version: `master-1789741422`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/cisco/openh264/archive/refs/tags/v2.6.0.tar.gz
  - `SHA256=558544ad358283a7ab2930d69a9ceddf913f4a51ee9bf1bfb9e377322af81a69`
- KDE's patches and extra files: `.kde-ci.yml`

## ext_openjpeg

- Package version: `master-1794826496`
- Recipe revision: `de99ddce916c900753a24351afdb50d28a9ec214`
- Source: https://github.com/uclouvain/openjpeg/archive/v2.5.4.tar.gz
  - `SHA256=a695fbe19c0165f295a8531b1e4e855cd94d0875d2f88ec4b61080677e27188a`
- KDE's patches and extra files: `.kde-ci.yml`

## ext_openssl

- Package version: `master-1789741783`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://www.openssl.org/source/openssl-1.1.1m.tar.gz
  - `SHA256=f89199be8b23ca45fc7cb9f1d8d3ee67312318286ad030f5316aca6462db6c96`
- KDE's patches and extra files: `.kde-ci.yml`, `README-UPDATERS-MSVC.md`

## ext_opus

- Package version: `master-1789741433`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://gitlab.xiph.org/xiph/opus.git at `v1.6.1`

## ext_png

- Package version: `master-1789741813`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://sourceforge.net/projects/libpng/files/libpng16/1.6.58/libpng-1.6.58.tar.gz
  - `SHA256=8c9b05b675ca7301a458df2c2e46f26e1d41ff36b8863f8c33530bc58c2e6225`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Fix-naming-of-a-symlink-for-libpng.dll.a.patch`

## ext_qt

- Package version: `master-1795622945`
- Recipe revision: `49d1513b119bec82ad5e6762302c6ca4734e35da`
- Source: https://invent.kde.org/szaman/qt5.git at `c718e171e81dbc94b0186e5e1294ef7afa495397`
- Qt module: https://invent.kde.org/szaman/qtbase.git at `80ee53e8d957bfbc5f8bb5a9a5f5054fa232f2f3`
- Qt module: https://invent.kde.org/szaman/qtdeclarative.git at `502c952001fb5f2a4bca8e3a6cade393bc04d25b`
- Qt module: https://invent.kde.org/qt/qt/qtimageformats.git at `adbc372b890ed90f006a6c4f3ca56bf0cba477ef`
- Qt module: https://invent.kde.org/szaman/qttools.git at `3cea28be7c7dfe6fd90d3eef88ac6c2307f09051`
- Qt module: https://invent.kde.org/qt/qt/qtsvg.git at `83296f10ebdb9a666b11dc69f3a148c38b9c425c`
- Qt module: https://invent.kde.org/qt/qt/qttranslations.git at `c38edd3a5501bcd53132e1e4abb7d25a98e0e1a9`
- Qt module: https://invent.kde.org/qt/qt/qtandroidextras.git at `3f8c9f144acbe921a759d261e1314614793f89e0`
- Qt module: https://invent.kde.org/qt/qt/qtquickcontrols2.git at `5465566a4ad9f6f9758bed304153f0c7fec3437b`
- Qt module: https://invent.kde.org/qt/qt/qtgraphicaleffects.git at `a2b1600300cda89804d48ec90e0068a075fecc8b`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Force-enable-16K-alignment-on-Android.patch`, `0001-android-Fix-build-with-NDK-27.patch`, `0001-androiddeloyqt-fix-needed-libs-argument-for-llvm-rea.patch`, `0001-macos-Fix-building-on-MacOS-26.patch`, `0002-android-Fix-ranlib-path-for-NDK-27.patch`, `qtdeclarative-clang21-registerid-enum-fix.patch`

## ext_quazip

- Package version: `master-1789742520`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/stachenov/quazip/archive/refs/tags/v1.4.tar.gz
  - `SHA256=79633fd3a18e2d11a7d5c40c4c79c1786ba0c74b59ad752e8429746fe1781dd6`
- KDE's patches and extra files: `.kde-ci.yml`

## ext_sdl2

- Package version: `master-1789741460`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/sh-zam/SDL-android-glue.git at `8babf290ece99a58a5354d52775bf79063cf7cf5`

## ext_seexpr

- Package version: `master-1795684616`
- Recipe revision: `3e9eb8a143c114aa33520421a67c8edfeef649ee`
- Source: https://download.kde.org/stable/kseexpr/4.0.4/kseexpr-4.0.4.0.tar.gz
  - `MD5=207a7f20fe8995cb0ae90424495a1c67`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Fix-cellnoise-voronoi-hash-working-differently-on-ar.patch`

## ext_tiff

- Package version: `master-1789741821`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://download.osgeo.org/libtiff/tiff-4.7.1.tar.gz
  - `SHA256=f698d94f3103da8ca7438d84e0344e453fe0ba3b7486e04c5bf7a9a3fabe9b69`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-android-Remove-windows-specifc-symbols-from-linker-s.patch`

## ext_unibreak

- Package version: `master-1789741388`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/adah1972/libunibreak/releases/download/libunibreak_7_0/libunibreak-7.0.tar.gz
  - `SHA256=8c9a6e121736cd0d5c890ae3ae96f3f4010a19aa040f1dbded833a62a87717d3`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Add-CMake-toolchain.patch`, `0002-Fix-cmake-toolchain-to-support-newly-added-files.patch`

## ext_vpx

- Package version: `master-1789741482`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://gitlab.freedesktop.org/gstreamer/meson-ports/libvpx.git at `1a9feea0ccde0dc100f00bd12a6fcd7b507ccc87`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Allow-shared-libraries-everywhere.patch`

## ext_webp

- Package version: `master-1789741830`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-1.6.0.tar.gz
  - `SHA256=e4ab7009bf0629fd11982d4c2aa83964cf244cffba7347ecd39019a9e38c4564`
- KDE's patches and extra files: `.kde-ci.yml`, `0007-fix-arm-build.patch`, `0008-sdl.patch`

## ext_xsimd

- Package version: `master-1789741391`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/xtensor-stack/xsimd/archive/refs/tags/14.1.0.tar.gz
  - `SHA256=8da77b66214e73565f6111ba494322c853552b7b40cff69779b42e2100eed16f`

## ext_zlib

- Package version: `master-1789741787`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/madler/zlib/releases/download/v1.3.2/zlib-1.3.2.tar.gz
  - `SHA256=bb329a0a2cd0274d05519d61c667c062e06990d72e125ee2dfa8de64f0119d16`
- KDE's patches and extra files: `.kde-ci.yml`, `0001-Prevent-invalid-inclusions-when-HAVE_-is-set-to-0.patch`

## ext_zug

- Package version: `master-1789741396`
- Recipe revision: `0fd95c4efca2e5b5024121bb0ccae5b353956cd9`
- Source: https://github.com/arximboldi/zug.git at `v0.1.2`
