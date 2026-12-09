// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QFontMetrics>
#include <QRect>
#include <QVariant>
#include <QWidget>

inline int krimbleMenuKSizeHint(const QFont &font)
{
    return qMax(20, QFontMetrics(font).height() + 5);
}

inline QRect krimbleMenuKRect(const QWidget *bar)
{
    const int height = bar->height() - bar->property("krimbleBarExtra").toInt();
    const int extent = qBound(0, height - 1, krimbleMenuKSizeHint(bar->font()));
    return QRect(2, (height - extent) / 2, extent, extent);
}
