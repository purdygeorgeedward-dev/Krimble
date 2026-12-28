/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once
#include <QPainter>
#include <QColor>
#include <QRectF>
#include <QtMath>

// Share the five equally spaced physical-pixel strokes across title bars.
// Compress pitch only when necessary; never paint past the available slot.
inline void krimblePaintPanelGripLines(QPainter &painter, const QRectF &area, qreal dpr, QColor color)
{
    dpr = qMax<qreal>(1.0, dpr);
    const int left = qRound(area.left() * dpr);
    const int right = qRound(area.right() * dpr);
    const int y = qRound(area.top() * dpr);
    const int h = qRound(area.bottom() * dpr) - y;
    constexpr int lines = 5;
    if (right - left < 8 || h < 2 * lines - 1) return;
    const int thick = qMin(3, qMax(1, h / 12));
    const int gap = qMin(9, (h - thick) / (lines - 1));
    if (gap <= thick) return;
    const int top = y + (h - ((lines - 1) * gap + thick)) / 2;
    color.setAlpha(150);
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.scale(1.0 / dpr, 1.0 / dpr);
    for (int i = 0; i < lines; ++i) {
        painter.fillRect(QRect(left, top + i * gap, right - left, thick), color);
    }
    painter.restore();
}
