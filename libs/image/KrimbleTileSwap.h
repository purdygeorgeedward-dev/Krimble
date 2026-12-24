/*
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef KRIMBLE_TILE_SWAP_H
#define KRIMBLE_TILE_SWAP_H

#include <functional>
#include <QtGlobal>
#include "kritaimage_export.h"

// See KisTileDataStore::swapOutAllTiles. Can be called from any thread.
KRITAIMAGE_EXPORT qint64 krimbleSwapOutAllTiles(const std::function<bool()> &shouldStop);

#endif
