#!/usr/bin/env bash
# Standalone Qt 6 widget regression tests; no Krita runtime or Android SDK required.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
cd "$ROOT"
g++ -std=c++17 -fPIC -Wall -O1 -Itools/textdlg-bench -Ilibs/ui -Ilibs/widgets \
  $(pkg-config --cflags Qt6Widgets) tools/button-audit/main.cpp libs/ui/KrimbleLogDialog.cpp \
  libs/ui/KrimbleBatchDialog.cpp libs/ui/KrimbleBatch.cpp \
  $(pkg-config --libs Qt6Widgets) -o "$BUILD/audit"
XDG_CACHE_HOME="$BUILD" QT_QPA_PLATFORM=offscreen "$BUILD/audit"
