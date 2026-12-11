#!/usr/bin/env bash
# Builds the actual Help dialog offscreen. Needs Qt 6 (preferred) or Qt 5 development files.
# Usage: build_help.sh OUTDIR WIDTH HEIGHT [part to go to] [word to find]
set -euo pipefail
R="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$(realpath -m "$1")"; W=$2; H=$3; shift 3
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
cd "$BUILD"
if pkg-config --exists Qt6Widgets; then QT=Qt6; else QT=Qt5; fi
if [[ "$QT" == Qt6 ]]; then
    RCC="$(pkg-config --variable=libexecdir Qt6Core)/rcc"
else
    RCC="$(pkg-config --variable=host_bins Qt5Core)/rcc"
fi
"${RCC_OVERRIDE:-$RCC}" -name aboutdata "$R/krita/data/aboutdata/aboutdata.qrc" -o aboutdata.cpp
g++ -std=c++17 -fPIC -Wall -O1 -I"$R/tools/textdlg-bench" -I"$R/libs/ui" \
    $(pkg-config --cflags "${QT}Widgets") "$R/libs/ui/KrimbleHelpDialog.cpp" \
    "$R/tools/help-bench/main.cpp" aboutdata.cpp $(pkg-config --libs "${QT}Widgets") -o help_dialog
QT_QPA_PLATFORM=offscreen ./help_dialog "$OUT" "$W" "$H" "$@"
