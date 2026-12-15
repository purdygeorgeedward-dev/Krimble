// SPDX-License-Identifier: GPL-2.0-or-later
// Krimble 2026-10-19: the fill methods shared by Edit > Fill > Content-Aware... and the healing brush (Smart Patch tool).
#pragma once
#include <QRect>
#include <QString>
#include <kis_types.h>
#include <functional>

namespace KrimbleFill {

enum Method {
    Sharp = 0,
    Smooth = 1,
    Classic = 2    // Krita's own Smart Patch fill
};

int savedMethod();              // the method chosen in the Tool Options (Sharp when none was chosen yet)
void saveMethod(int method);

// Fills the pixels of imageDev that maskDev (an 8-bit soft alpha device) covers, with Sharp or Smooth, on the part of the picture around them
// (inside `bounds`). If selection is supplied, coverage is multiplied by its opacity.
// Returns false if the custom method cannot fill; callers report the failure rather
// than silently substituting Classic. Classic is selected explicitly.
bool fill(KisPaintDeviceSP imageDev, KisPaintDeviceSP maskDev, const QRect &bounds, int method, int patchRadius = 3, int accuracy = 50, KisSelectionSP selection = KisSelectionSP(), const std::function<bool(float)> &progress = {});

QString lastStatus();

}
