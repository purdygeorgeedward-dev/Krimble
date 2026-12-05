/*
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
// Krimble 2026-11-29 (George, ref 1000445726.jpg, the industry standard's Macintosh version 1.0.7: "Toolbox in black and white
// theme needs to look exactly like this." "The whole interface needs to look like classic Mac ps version 1.0 style."):
// drawing for the Black and White theme's toolbox, used by KoToolBoxButton (the grid) and KoToolBoxDocker (the striped
// title bar). Painted once per paint, from the widgets' own paint code. No watchers.
#pragma once

#include <QPainter>
#include <QRectF>
#include <QApplication>
#include <QPaintDevice>
#include <QPixmap>
#include <QPolygonF>
#include <QTransform>

namespace KrimbleBW
{
// the theme is on (set once by thememanager.cpp)
inline bool on() { return qApp->property("krimbleBWTheme").toBool(); }

// Krimble 2026-11-29 (George: "Check black and white grips." - same rule as 1000445670.jpg, "Use real pixels"): every line
// below is drawn on whole screen pixels, so all lines and stripes come out the same thickness

// the painter's screen pixels per unit
inline qreal dprOf(const QPainter &p) { return (p.device() && p.device()->devicePixelRatioF() > 1.0) ? p.device()->devicePixelRatioF() : 1.0; }

// one line: 1 unit (the 1-pixel lines of the original at 72 dpi), in whole screen pixels
inline int linePx(qreal dpr) { return qMax(1, qRound(dpr)); }

// a rectangle in units, turned into whole screen pixels
inline QRect toPx(const QRectF &r, qreal dpr)
{
    const int l = qRound(r.left() * dpr), t = qRound(r.top() * dpr);
    return QRect(l, t, qRound((r.left() + r.width()) * dpr) - l, qRound((r.top() + r.height()) * dpr) - t);
}

// each tool cell draws its right and bottom line; the toolbox outline gives the left and top line, so the cells make one grid
// 2026-11-30 10:15 MST (.86, George: "On the black and white theme it needs an outer black line and white interior to match the proportions of the old Mac version. A frame." refs mac-toolbox.png and the old Mac about box):
// the grid now sits inside a white margin, as on the old Mac, so the lines are only between cells: the cell in the last
// column of its row leaves out its right line (rightLine false), so no line runs down beside the white margin
// inline void paintCellLines(QPainter &p, const QRectF &r)
inline void paintCellLines(QPainter &p, const QRectF &r, bool rightLine = true)
{
    const qreal dpr = dprOf(p);
    const int t = linePx(dpr);
    const QRect c = toPx(r, dpr);
    p.save();
    p.setRenderHint(QPainter::Antialiasing, false);
    p.scale(1.0 / dpr, 1.0 / dpr);
    // p.fillRect(QRect(c.left() + c.width() - t, c.top(), t, c.height()), Qt::black);
    if (rightLine) p.fillRect(QRect(c.left() + c.width() - t, c.top(), t, c.height()), Qt::black);
    p.fillRect(QRect(c.left(), c.top() + c.height() - t, c.width(), t), Qt::black);
    p.restore();
}

// the striped title bar: white, seven black stripes with gaps the same as the stripes, a white margin at each end, a black
// line under it
inline void paintTitleStripes(QPainter &p, const QRectF &r)
{
    const qreal dpr = dprOf(p);
    const int t = linePx(dpr);
    const QRect c = toPx(r, dpr);
    p.save();
    p.setRenderHint(QPainter::Antialiasing, false);
    p.scale(1.0 / dpr, 1.0 / dpr);
    p.fillRect(c, Qt::white);
    const int stripes = 7;
    const int block = stripes * t + (stripes - 1) * t;
    const int top = c.top() + (c.height() - t - block) / 2;
    const int margin = qMax(2 * t, qRound(c.width() * 0.04));
    for (int i = 0; i < stripes; ++i) p.fillRect(QRect(c.left() + margin, top + i * 2 * t, c.width() - 2 * margin, t), Qt::black);
    p.fillRect(QRect(c.left(), c.top() + c.height() - t, c.width(), t), Qt::black);
    p.restore();
}

// the toolbox's outer outline (George, ref 1000445735.png, "It needs an outline to match the picture." "should just have a plain
// black outline instead of a bevel"): 2 units, black
inline void paintOutline(QPainter &p, const QRectF &r)
{
    const qreal dpr = dprOf(p);
    // const int t = 2 * linePx(dpr);
    // 2026-12-05 1:55 AM MST (George, 1.0.88: "In black and white theme the black lines in the toolbox should be thicker." "I think the lines of the scrollbar could be thicker."): the toolbox outline is three units, one more than its grid lines
    const int t = 3 * linePx(dpr);
    const QRect c = toPx(r, dpr);
    p.save();
    p.setRenderHint(QPainter::Antialiasing, false);
    p.scale(1.0 / dpr, 1.0 / dpr);
    p.fillRect(QRect(c.left(), c.top(), c.width(), t), Qt::black);
    p.fillRect(QRect(c.left(), c.top() + c.height() - t, c.width(), t), Qt::black);
    p.fillRect(QRect(c.left(), c.top(), t, c.height()), Qt::black);
    p.fillRect(QRect(c.left() + c.width() - t, c.top(), t, c.height()), Qt::black);
    p.restore();
}

// Krimble 2026-11-29 (George, ref 1000445749.jpg: "All" - the scroll bars, the window title bars and the whole look):

// thin black stripes across a rectangle, a stripe and a gap of one line each, on whole screen pixels (title bars)
inline void paintStripes(QPainter &p, const QRectF &r)
{
    const qreal dpr = dprOf(p);
    const int t = linePx(dpr);
    const QRect c = toPx(r, dpr);
    p.save();
    p.setRenderHint(QPainter::Antialiasing, false);
    p.scale(1.0 / dpr, 1.0 / dpr);
    const int count = qMax(1, (c.height() - 4 * t) / (2 * t));
    const int top = c.top() + (c.height() - (2 * count - 1) * t) / 2;
    for (int i = 0; i < count; ++i) p.fillRect(QRect(c.left(), top + i * 2 * t, c.width(), t), Qt::black);
    p.restore();
}

// the 50% gray of a one-bit screen: a checkerboard of black and white dots, each dot one line wide
inline void paintDither(QPainter &p, const QRectF &r)
{
    const qreal dpr = dprOf(p);
    const int t = linePx(dpr);
    const QRect c = toPx(r, dpr);
    QPixmap tile(2 * t, 2 * t);
    tile.fill(Qt::white);
    {
        QPainter tp(&tile);
        tp.fillRect(QRect(0, 0, t, t), Qt::black);
        tp.fillRect(QRect(t, t, t, t), Qt::black);
    }
    p.save();
    p.setRenderHint(QPainter::Antialiasing, false);
    p.scale(1.0 / dpr, 1.0 / dpr);
    p.setBrushOrigin(0, 0);
    p.fillRect(c, QBrush(tile));
    p.restore();
}

// a black frame one line wide around a rectangle, on whole screen pixels
// inline void paintFrame(QPainter &p, const QRectF &r, const QColor &fill = QColor())
// 2026-12-05 1:55 AM MST (George, 1.0.88: "In black and white theme the black lines in the toolbox should be thicker." "I think the lines of the scrollbar could be thicker."): weight sets how many screen units wide the frame is (scroll bars pass 2)
inline void paintFrame(QPainter &p, const QRectF &r, const QColor &fill = QColor(), int weight = 1)
{
    const qreal dpr = dprOf(p);
    // const int t = linePx(dpr);
    const int t = qMax(1, weight) * linePx(dpr);
    const QRect c = toPx(r, dpr);
    p.save();
    p.setRenderHint(QPainter::Antialiasing, false);
    p.scale(1.0 / dpr, 1.0 / dpr);
    if (fill.isValid()) p.fillRect(c, fill);
    p.fillRect(QRect(c.left(), c.top(), c.width(), t), Qt::black);
    p.fillRect(QRect(c.left(), c.top() + c.height() - t, c.width(), t), Qt::black);
    p.fillRect(QRect(c.left(), c.top(), t, c.height()), Qt::black);
    p.fillRect(QRect(c.left() + c.width() - t, c.top(), t, c.height()), Qt::black);
    p.restore();
}

// the scroll arrow: a hollow arrow (a head on a short stem) outlined in black, pointing up, down, left or right
// (direction: 0 up, 1 down, 2 left, 3 right)
inline void paintScrollArrow(QPainter &p, const QRectF &r, int direction)
{
    const qreal s = qMin(r.width(), r.height()) * 0.62;
    const QPointF c = r.center();
    QPolygonF up;   // drawn pointing up, then turned
    up << QPointF(0, -0.5) << QPointF(0.5, 0.02) << QPointF(0.22, 0.02) << QPointF(0.22, 0.5)
       << QPointF(-0.22, 0.5) << QPointF(-0.22, 0.02) << QPointF(-0.5, 0.02);
    QTransform m;
    m.translate(c.x(), c.y());
    m.rotate(direction == 1 ? 180 : direction == 2 ? -90 : direction == 3 ? 90 : 0);
    m.scale(s, s);
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setBrush(Qt::white);
    p.setPen(QPen(Qt::black, linePx(dprOf(p)) / dprOf(p), Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
    p.drawPolygon(m.map(up));
    p.restore();
}
}
