/*
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
// Krimble 2026-11-29 (George, ref 1000445791.png, the industry standard's 2015 dark interface: "In Charcoal theme the selected
// tool icon in the toolbox should be darker gray with a black shadow line inside to show it's selected, and that version of the
// tool icons has a tiny black shadow edge above and light shading." "Match the shadow box style for charcoal theme."):
// drawing for the Charcoal theme's toolbox, used by KoToolBoxButton. Lines on whole screen pixels. No watchers.
// Sampled from the reference: box line #242424, box face #404040 at the top to #373737 at the bottom, a light line #5d5d5d
// under the box; symbols light gray, lighter at the top (#d2d2d2) than at the bottom (#a8a8a8), with a black edge above.
#pragma once

#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QIcon>
#include <QPixmap>
#include <QApplication>

namespace KrimbleCharcoal
{
inline bool on() { return qApp->property("krimbleCharcoalTheme").toBool(); }

inline qreal dprOf(const QPainter &p) { return (p.device() && p.device()->devicePixelRatioF() > 1.0) ? p.device()->devicePixelRatioF() : 1.0; }

// the pressed-in box behind the selected tool
inline void paintSunkenBox(QPainter &p, const QRectF &cell)
{
    const qreal dpr = dprOf(p);
    const int t = qMax(1, qRound(dpr));   // one line, in screen pixels
    const QRectF r = cell.adjusted(2, 2, -2, -2);
    const QRect c(qRound(r.left() * dpr), qRound(r.top() * dpr), qRound(r.width() * dpr), qRound(r.height() * dpr) - t);
    const qreal round = 3.0 * dpr;
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(1.0 / dpr, 1.0 / dpr);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0x5d, 0x5d, 0x5d));                       // the light line under the box
    p.drawRoundedRect(QRectF(c).translated(0, t), round, round);
    p.setBrush(QColor(0x24, 0x24, 0x24));                       // the dark line around the box
    p.drawRoundedRect(QRectF(c), round, round);
    // QLinearGradient face(c.topLeft(), c.bottomLeft());
    // face.setColorAt(0.0, QColor(0x40, 0x40, 0x40));
    // face.setColorAt(1.0, QColor(0x37, 0x37, 0x37));
    // p.setBrush(face);
    // 2026-11-30 12:40 MST (.86, Cat Grey, George's value from the regular Ps: "#393939 inside the selected tool."): one flat color
    p.setBrush(QColor(0x39, 0x39, 0x39));
    p.drawRoundedRect(QRectF(c).adjusted(t, t, -t, 0), qMax<qreal>(0.0, round - t), qMax<qreal>(0.0, round - t));
    // p.fillRect(QRect(c.left() + t + qRound(round / 2), c.top() + t, c.width() - 2 * t - 2 * qRound(round / 2), t), QColor(0x33, 0x33, 0x33));   // a second dark line inside the top
    p.restore();
}

// One logical unit of offset for a 16-unit icon, proportional at every other
// size. Compute once in the physical raster's pixels, with round-to-nearest.
constexpr int scaledShadowOffset(int height)
{
    return height < 8 ? 1 : (height + 8) / 16;
}
static_assert(scaledShadowOffset(12) == 1, "Small icon remains crisp at 1x.");
static_assert(scaledShadowOffset(16) == 1, "Default offset is retained at 1x.");
static_assert(scaledShadowOffset(32) == 2, "Large icon doubles its offset at 1x.");
static_assert(scaledShadowOffset(48) == 3, "Default icon at 3x density.");
static_assert(scaledShadowOffset(96) == 6, "Large icon at 3x density.");
static_assert(scaledShadowOffset(44) == 3, "Small icon on the A26-sized Qt density.");
static_assert(scaledShadowOffset(59) == 4, "Default icon on the A26-sized Qt density.");
static_assert(scaledShadowOffset(118) == 7, "Large icon on the A26-sized Qt density.");
static_assert(scaledShadowOffset(24) == 2, "Scale by physical height even for non-square icons.");
// The tool symbol: light gray, with a black edge above it. Keep the old offset
// for any non-toolbox caller; the toolbox explicitly opts into proportional scaling.
inline QIcon chiselIcon(const QIcon &icon, const QSize &size, qreal dpr, bool proportionalShadow = false)
{
    const QSize px = size * dpr;
    QPixmap src = icon.pixmap(px);
    if (src.isNull()) return icon;
    src.setDevicePixelRatio(1.0);
    const int t = proportionalShadow ? scaledShadowOffset(src.height()) : qMax(1, qRound(dpr));
    QPixmap out(src.size());
    out.fill(Qt::transparent);
    {
        QPixmap black(src.size());
        black.fill(Qt::transparent);
        {
            QPainter b(&black);
            b.drawPixmap(0, 0, src);
            b.setCompositionMode(QPainter::CompositionMode_SourceIn);
            b.fillRect(black.rect(), Qt::black);
        }
        QPixmap light(src.size());
        light.fill(Qt::transparent);
        {
            QPainter l(&light);
            l.drawPixmap(0, 0, src);
            l.setCompositionMode(QPainter::CompositionMode_SourceIn);
            // QLinearGradient shade(0, 0, 0, light.height());
            // shade.setColorAt(0.0, QColor(0xd2, 0xd2, 0xd2));
            // shade.setColorAt(1.0, QColor(0xa8, 0xa8, 0xa8));
            // l.fillRect(light.rect(), shade);
            // 2026-11-30 12:40 MST (.86, Cat Grey, George's value from the regular Ps: "toolbox icons in #E7E7E7"): one flat color
            // l.fillRect(light.rect(), QColor(0xe7, 0xe7, 0xe7));
            l.fillRect(light.rect(), QColor(0xdc, 0xdc, 0xdc));   // 12:45 MST: George's newer value, "#DCDCDC Tool icons"
        }
        QPainter o(&out);
        o.drawPixmap(0, -t, black);   // the black edge above
        o.drawPixmap(0, 0, light);
    }
    out.setDevicePixelRatio(dpr);
    return QIcon(out);
}
}
