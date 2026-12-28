/*
 * SPDX-FileCopyrightText: 2015 Friedrich W. H. Kossebau <kossebau@kde.org>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KoToolBoxButton_p.h"
#include "KrimbleCharcoalLook.h"
#include "KrimbleBWLook.h"

#include <kis_debug.h>

#include <KoToolManager.h>
#include <QAction>
#include <QPalette>
#include <QPainter>
#include <QHash>
#include <QRegularExpression>
#include <QtMath>
#include <functional>
#include <QConicalGradient>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QPaintEvent>
#include <QStylePainter>
#include <QStyleOptionToolButton>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QApplication>
#include <klocalizedstring.h>
#include <QKeySequence>
#include <KoIcon.h>
#include <kis_icon_utils.h>
#include "KrimbleToolboxIcons.h"

KoToolBoxButton::KoToolBoxButton(KoToolAction *toolAction, QWidget *parent)
    : QToolButton(parent)
    , m_toolAction(toolAction)
{
    setObjectName(m_toolAction->id());
    // ensure same L&F
    setCheckable(true);
    setAutoRaise(true);
    setProperty("krimbleGlowHooked", true);
    setIcon(KrimbleToolboxIcons::icon(m_toolAction->iconName()));

    // only a fallback
    setToolTip(m_toolAction->toolTip());

    connect(this, SIGNAL(clicked(bool)), m_toolAction, SLOT(trigger()));

    m_krimbleTimer.setSingleShot(true);
    m_krimbleTimer.setInterval(250);
    connect(&m_krimbleTimer, &QTimer::timeout, this, [this]() {
        if (!m_krimbleLongPress || !isDown()) return;
        m_krimbleLongPressFired = true;
        setDown(false);
        Q_EMIT krimbleLongPressed();
    });
}

void KoToolBoxButton::mousePressEvent(QMouseEvent *event)
{
    m_krimbleLongPressFired = false;
    if (m_krimbleLongPress && event->button() == Qt::LeftButton) {
        m_krimblePressPos = event->pos();
        m_krimbleTimer.start();
    }
    QToolButton::mousePressEvent(event);
}

void KoToolBoxButton::mouseMoveEvent(QMouseEvent *event)
{
    if (m_krimbleTimer.isActive() && (event->pos() - m_krimblePressPos).manhattanLength() > QApplication::startDragDistance() * 2) {
        m_krimbleTimer.stop();
    }
    QToolButton::mouseMoveEvent(event);
}

void KoToolBoxButton::mouseReleaseEvent(QMouseEvent *event)
{
    m_krimbleTimer.stop();
    if (m_krimbleLongPressFired) {   // the long press opened the flyout: this release is not a tap on the button
        m_krimbleLongPressFired = false;
        event->accept();
        return;
    }
    QToolButton::mouseReleaseEvent(event);
}

// the system also turns a long press into a context menu event, which would open the toolbox's own menu on top of the flyout
void KoToolBoxButton::contextMenuEvent(QContextMenuEvent *event)
{
    if (m_krimbleLongPress) {
        event->accept();
        return;
    }
    QToolButton::contextMenuEvent(event);
}

void KoToolBoxButton::krimbleRefreshIcon()
{
    // setIcon(KrimbleToolboxIcons::icon(m_toolAction->iconName()));
    setIcon(KrimbleToolboxIcons::icon(m_krimbleIconOverride.isEmpty() ? m_toolAction->iconName() : m_krimbleIconOverride));
    krimbleFitIconSize();
}

void KoToolBoxButton::krimbleFitIconSize()
{
    if (!m_toolAction) return;
    const bool picture = KrimbleToolboxIcons::colorMode() && KrimbleToolboxIcons::hasPicture(m_toolAction->iconName());
    if (picture) {
        const int side = qMin(width(), height());
        if (side < 8) return;   // not laid out yet; resizeEvent comes later
        if (!m_krimbleColorFit || iconSize() != m_krimbleSetIconSize) m_krimbleBaseIconSize = iconSize();   // a size from the toolbox since we set ours is the new base
        const int wanted = qRound(side * 0.92);
        m_krimbleSetIconSize = QSize(wanted, wanted);
        m_krimbleColorFit = true;
        if (iconSize() != m_krimbleSetIconSize) setIconSize(m_krimbleSetIconSize);
    } else if (m_krimbleColorFit) {
        m_krimbleColorFit = false;
        if (m_krimbleBaseIconSize.isValid()) setIconSize(m_krimbleBaseIconSize);
    }
}

void KoToolBoxButton::resizeEvent(QResizeEvent *event)
{
    QToolButton::resizeEvent(event);
    krimbleFitIconSize();
}

void KoToolBoxButton::showEvent(QShowEvent *event)
{
    QToolButton::showEvent(event);
    krimbleFitIconSize();
}

void KoToolBoxButton::attachAction(QAction *action)
{
    if (!action) {
        return;
    }

    connect(action, SIGNAL(changed()), SLOT(slotUpdateActionData()));
    setDataFromToolAction(action);
}

void KoToolBoxButton::setHighlightColor()
{
    setPalette(qApp->palette());
    const QString sheet = isChecked() ? QStringLiteral("QToolButton { border: none; background: transparent; }") : QString();
    if (styleSheet() != sheet) setStyleSheet(sheet);   // unchanged: no restyle
}

void KoToolBoxButton::setDataFromToolAction(QAction *action)
{
    if (!action) {
        warnUI << "No tool action available, using fallback!";
        setToolTip(m_toolAction->toolTip());
        return;
    }
    {
        QString tip = action->toolTip();
        if (tip.trimmed().isEmpty() && m_toolAction) tip = m_toolAction->toolTip();
        tip.replace(QRegularExpression(QStringLiteral("\\sTool(\\s*\\(|\\s*$)")), QStringLiteral("\\1"));
        setToolTip(tip);
    }
}

void KoToolBoxButton::slotUpdateActionData()
{
    QAction *action = qobject_cast<QAction*>(sender());
    if (action) {
        setDataFromToolAction(action);
    }
}

// 2026-12-05 5:25 PM MST (George, Brimstone demo: "Why are the hilights on the left cut off?"): which sides of a tool cell carry a
// cell line drawn inside the cell itself (krimblePaintBWCell): the right and bottom always, the left when no tool sits to its left,
// the top when no tool sits above it. The raised box keeps its bevel inside those lines, so no line covers a highlight.
static void krimbleCellOpenSides(QWidget *button, bool *left, bool *top)
{
    *left = true; *top = true;
    QWidget *section = button->parentWidget();
    QWidget *box = section ? section->parentWidget() : nullptr;
    if (!box) return;
    const QRect me(button->mapTo(box, QPoint(0, 0)), button->size());
    Q_FOREACH (QToolButton *other, box->findChildren<QToolButton*>()) {
        if (other == button || !other->isVisible()) continue;
        if (!qobject_cast<KoToolBoxButton*>(other) && other->objectName() != QLatin1String("krimbleUndoButton")) continue;
        const QRect o(other->mapTo(box, QPoint(0, 0)), other->size());
        if (qAbs(o.top() - me.top()) <= 1 && qAbs(o.right() + 1 - me.left()) <= 1) *left = false;
        if (qAbs(o.left() - me.left()) <= 1 && qAbs(o.bottom() + 1 - me.top()) <= 1) *top = false;
    }
}

void KoToolBoxButton::krimblePaintRaisedBox(QWidget *widget, bool down)
{
    QPainter box(widget);
    box.setRenderHint(QPainter::Antialiasing, false);
    // 2026-12-05 5:15 PM MST (George, Brimstone vs the old v4 and v6 toolboxes he sent: "Do the white parts in the icons and the other
    // changes." "Try to match as much as you can, please."): in Brimstone the box fills the whole cell (no gap to the next tool; the grid
    // lines are drawn over it, krimblePaintBWCell), with a strong bevel in Brimstone's own colors: white top and left, #808080 right and
    // bottom on a #c0c0c0 face. The selected tool sinks in dark: a #808080 face, black top and left, white right and bottom.
    if (qApp->property("krimbleBrimstoneTheme").toBool()) {
        // const QRect c = widget->rect();
        // const int bt = qMax(2, qRound(qMin(c.width(), c.height()) * 0.075));
        // box.fillRect(c, down ? QColor(128, 128, 128) : QColor(192, 192, 192));
        // 2026-12-05 5:25 PM MST (George: "Why are the hilights on the left cut off?"): the left column's left line and the top row's
        // top line were drawn over the white bevel. Now drawn in screen pixels, with the bevel inside the cell's own lines.
        const qreal dpr = KrimbleBW::dprOf(box);
        const QRect whole = KrimbleBW::toPx(QRectF(widget->rect()), dpr);
        const int lt = KrimbleBW::linePx(dpr);
        bool openLeft = true, openTop = true;
        krimbleCellOpenSides(widget, &openLeft, &openTop);
        const QRect c = whole.adjusted(openLeft ? lt : 0, openTop ? lt : 0, -lt, -lt);
        const int side = qMin(c.width(), c.height());
        const int highlight = qMax(qRound(2 * dpr), qRound(side * 0.085));
        const int shadow = qMax(highlight + qRound(dpr), qRound(side * 0.15));
        const QRect inner = c.adjusted(highlight, highlight, -shadow, -shadow);
        box.scale(1.0 / dpr, 1.0 / dpr);
        box.fillRect(whole, down ? QColor(128, 128, 128) : QColor(192, 192, 192));
        const QColor tl = down ? QColor(0, 0, 0) : QColor(255, 255, 255);
        const QColor br = down ? QColor(255, 255, 255) : QColor(128, 128, 128);
        box.setPen(Qt::NoPen);
        QPolygon bp;
        bp << c.topLeft() << c.topRight() << inner.topRight() << inner.topLeft() << inner.bottomLeft() << c.bottomLeft();
        box.setBrush(tl); box.drawPolygon(bp);
        bp.clear();
        bp << c.bottomRight() << c.bottomLeft() << inner.bottomLeft() << inner.bottomRight() << inner.topRight() << c.topRight();
        box.setBrush(br); box.drawPolygon(bp);
        return;
    }
    const bool venus = qApp->property("krimbleVenusTheme").toBool();
    if (!venus) {
        // 2026-12-28 05:24 MST (George: "The six pixel button bevels are perfect btw.").
        // Raised is a perimeter treatment only. The unselected face, glyph, selected state
        // and hit area are untouched. Equal six-physical-pixel mitered highlight/shadow.
        const qreal dpr = KrimbleBW::dprOf(box);
        const QRect px = KrimbleBW::toPx(QRectF(widget->rect()), dpr);
        const int thickness = qMin(6, (qMin(px.width(), px.height()) - 1) / 2);
        if (thickness <= 0) return;
        const QColor base = widget->palette().color(QPalette::Window);
        const QColor lift(qRound(base.red() + (255 - base.red()) * 0.20),
                          qRound(base.green() + (255 - base.green()) * 0.20),
                          qRound(base.blue() + (255 - base.blue()) * 0.20));
        const QColor shade = base.lighter(70);
        const QColor tl = down ? shade : lift;
        const QColor br = down ? lift : shade;
        box.scale(1.0 / dpr, 1.0 / dpr);
        const qreal x = px.x(), y = px.y(), w = px.width(), h = px.height(), t = thickness;
        box.setPen(Qt::NoPen);
        box.setBrush(tl);
        box.drawPolygon(QPolygonF() << QPointF(x,y) << QPointF(x+w,y) << QPointF(x+w-t,y+t) << QPointF(x+t,y+t));
        box.drawPolygon(QPolygonF() << QPointF(x,y) << QPointF(x+t,y+t) << QPointF(x+t,y+h-t) << QPointF(x,y+h));
        box.setBrush(br);
        box.drawPolygon(QPolygonF() << QPointF(x+w,y) << QPointF(x+w,y+h) << QPointF(x+w-t,y+h-t) << QPointF(x+w-t,y+t));
        box.drawPolygon(QPolygonF() << QPointF(x,y+h) << QPointF(x+w,y+h) << QPointF(x+w-t,y+h-t) << QPointF(x+t,y+h-t));
        return;
    }
    // Venus retains its separately approved theme-specific rendering.
    const QRect r = venus ? widget->rect() : widget->rect().adjusted(1, 1, -1, -1);
    const QColor krimbleWindow = qApp->palette().color(QPalette::Window);
    const bool krimbleLight = krimbleWindow.lightness() > 150;
    // Keep the raised face lighter than the toolbox in dark themes.
    const QColor face = krimbleLight ? krimbleWindow.darker(108) : krimbleWindow.lighter(150);
    const int side = qMin(r.width(), r.height());
    const int highlight = venus ? qBound(1, qRound(side * 0.06), 2) : qMax(2, qRound(side * 0.085));
    const int shadow = venus ? highlight : qMax(highlight + 1, qRound(side * 0.15));
    box.fillRect(r, face);

    const QColor topTone = down ? QColor(0, 0, 0, 170) : QColor(255, 255, 255, 150);
    const QColor leftTone = down ? QColor(0, 0, 0, 130) : QColor(255, 255, 255, 100);
    const QColor rightTone = down ? QColor(255, 255, 255, 100) : QColor(0, 0, 0, 145);
    const QColor bottomTone = down ? QColor(255, 255, 255, 150) : QColor(0, 0, 0, 190);
    const QRect inner = r.adjusted(highlight, highlight, -shadow, -shadow);
    box.setPen(Qt::NoPen);
    box.setBrush(topTone);
    box.drawPolygon(QPolygon() << r.topLeft() << r.topRight() << inner.topRight() << inner.topLeft());
    box.setBrush(leftTone);
    box.drawPolygon(QPolygon() << r.topLeft() << inner.topLeft() << inner.bottomLeft() << r.bottomLeft());
    box.setBrush(rightTone);
    box.drawPolygon(QPolygon() << r.topRight() << r.bottomRight() << inner.bottomRight() << inner.topRight());
    box.setBrush(bottomTone);
    box.drawPolygon(QPolygon() << r.bottomLeft() << inner.bottomLeft() << inner.bottomRight() << r.bottomRight());
}

// 2026-12-01 (George, old Mac ref: "Black and white theme still has unfinished toolbar. It should look like this."):
// a closed grid cell: every cell draws its right and bottom line, and also its left line when no tool sits to its left and
// its top line when no tool sits above it, so the lines meet into one grid, one line thick, closed on every side.
// Neighbours are looked for across all the toolbox's groups (the groups flow into one grid in Black and White, KoToolBoxLayout_p.h).
// void KoToolBoxButton::krimblePaintBWCell(QToolButton *button)
void KoToolBoxButton::krimblePaintBWCell(QToolButton *button, int lineScale)   // 2026-12-05 5:15 PM MST: lineScale (Brimstone 1)
{
    QWidget *section = button->parentWidget();
    QWidget *box = section ? section->parentWidget() : nullptr;
    bool left = true, top = true;
    if (box) {
        const QRect me(button->mapTo(box, QPoint(0, 0)), button->size());
        Q_FOREACH (QToolButton *other, box->findChildren<QToolButton*>()) {
            if (other == button || !other->isVisible()) continue;
            if (!qobject_cast<KoToolBoxButton*>(other) && other->objectName() != QLatin1String("krimbleUndoButton")) continue;
            const QRect o(other->mapTo(box, QPoint(0, 0)), other->size());
            if (qAbs(o.top() - me.top()) <= 1 && qAbs(o.right() + 1 - me.left()) <= 1) left = false;
            if (qAbs(o.left() - me.left()) <= 1 && qAbs(o.bottom() + 1 - me.top()) <= 1) top = false;
        }
    }
    QPainter p(button);
    const qreal dpr = KrimbleBW::dprOf(p);
    // const int t = KrimbleBW::linePx(dpr);
    // 2026-12-05 1:55 AM MST (George, 1.0.88: "In black and white theme the black lines in the toolbox should be thicker." "I think the lines of the scrollbar could be thicker."): the grid lines are two screen units
    // const int t = 2 * KrimbleBW::linePx(dpr);
    const int t = qMax(1, lineScale) * KrimbleBW::linePx(dpr);   // 2026-12-05 5:15 PM MST: Black and White 2, Brimstone 1
    const QRect c = KrimbleBW::toPx(QRectF(button->rect()), dpr);
    p.setRenderHint(QPainter::Antialiasing, false);
    p.scale(1.0 / dpr, 1.0 / dpr);
    p.fillRect(QRect(c.left() + c.width() - t, c.top(), t, c.height()), Qt::black);
    p.fillRect(QRect(c.left(), c.top() + c.height() - t, c.width(), t), Qt::black);
    if (left) p.fillRect(QRect(c.left(), c.top(), t, c.height()), Qt::black);
    if (top) p.fillRect(QRect(c.left(), c.top(), c.width(), t), Qt::black);
}

// 2026-12-05 5:15 PM MST (George, Brimstone vs the old v4 and v6 toolboxes: "Do the white parts in the icons"): on the old toolboxes the
// inside of each symbol is white (the marquee, the eraser, the lens of the magnifier, the bucket). Every closed space inside the symbol,
// a space that the outside cannot reach, is filled white under the symbol. Small gaps in a dashed line (the marquee, the lasso) are bridged
// first, so a dashed shape counts as closed; a notch open to the outside stays clear. Solid symbols have no inside and stay as they are.
// The result is kept, so this runs once per symbol and size.
// 2026-12-06 5:25 PM MST (Shadow icons: "They actually have a reverse shadow, a dark version above and behind the white instead of below."
// / "don't put shadows on the sparkles" / "why are those so low res???"): the symbol in #DCDCDC with a black copy one screen unit above and
// behind it. The offset scales in whole physical pixels with the icon (one logical unit for the default 16-unit icon).
// Both layers are drawn at the screen's real pixel count, so the symbol stays sharp.
// The black copy comes from `shadowSource`: the same symbol, except where a
// symbol has sparkles (the magic wand), whose sparkles get no shadow.
static QIcon krimbleShadowIcon(const QIcon &icon, const QIcon &shadowSource, const QSize &size, qreal dpr)
{
    if (icon.isNull() || size.isEmpty()) return icon;
    const QSize px(qRound(size.width() * dpr), qRound(size.height() * dpr));
    auto at = [&px](const QIcon &i) {
        QPixmap p = i.pixmap(px);
        if (!p.isNull() && p.size() != px) p = p.scaled(px, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        p.setDevicePixelRatio(1.0);
        return p;
    };
    const QPixmap src = at(icon);
    const QPixmap shadowSrc = at(shadowSource.isNull() ? icon : shadowSource);
    if (src.isNull()) return icon;
    static QHash<QString, QPixmap> cache;
    const int t = KrimbleCharcoal::scaledShadowOffset(px.height());
    const QString key = QStringLiteral("%1/%2/%3x%4/%5").arg(src.cacheKey()).arg(shadowSrc.cacheKey()).arg(px.width()).arg(px.height()).arg(t);
    if (!cache.contains(key)) {
        if (cache.size() > 300) cache.clear();
        auto tinted = [](const QPixmap &from, const QColor &c) {
            QPixmap out(from.size());
            out.fill(Qt::transparent);
            QPainter q(&out);
            q.drawPixmap(0, 0, from);
            q.setCompositionMode(QPainter::CompositionMode_SourceIn);
            q.fillRect(out.rect(), c);
            return out;
        };
        QPixmap out(px);
        out.fill(Qt::transparent);
        {
            QPainter o(&out);
            o.drawPixmap(0, -t, tinted(shadowSrc.isNull() ? src : shadowSrc, Qt::black));   // the dark copy above and behind
            o.drawPixmap(0, 0, tinted(src, QColor(0xdc, 0xdc, 0xdc)));
        }
        cache.insert(key, out);
    }
    QPixmap out = cache.value(key);
    out.setDevicePixelRatio(dpr);
    return QIcon(out);
}

QIcon KoToolBoxButton::krimbleWhiteFill(const QIcon &icon, const QSize &size, qreal dpr)
{
    if (icon.isNull() || size.isEmpty()) return icon;
    const QPixmap source = icon.pixmap(size * dpr);
    if (source.isNull()) return icon;
    static QHash<QString, QPixmap> krimbleCache;
    const QString key = QStringLiteral("%1/%2x%3").arg(source.cacheKey()).arg(source.width()).arg(source.height());
    if (!krimbleCache.contains(key)) {
        if (krimbleCache.size() > 300) krimbleCache.clear();
        const QImage img = source.toImage().convertToFormat(QImage::Format_ARGB32);
        const int W = img.width(), H = img.height();
        // const int r = qMax(1, qRound(qMin(W, H) * 0.05));   // the widest gap in a dashed line that still counts as closed: 2r
        const int r = qMax(1, qRound(qMin(W, H) * 0.035));   // 2026-12-05 5:45 PM MST: 3.5% (the move arrows' gaps stay open)
        // the symbol's own pixels (more than half covered)
        QVector<uchar> ink(W * H, 0);
        for (int y = 0; y < H; ++y) {
            const QRgb *line = reinterpret_cast<const QRgb *>(img.constScanLine(y));
            for (int x = 0; x < W; ++x) ink[y * W + x] = qAlpha(line[x]) >= 128 ? 1 : 0;
        }
        // // a square grow by r (rows, then columns)
        // auto grow = [W, H](const QVector<uchar> &in, int g) {
        //     QVector<uchar> rows(W * H, 0), out(W * H, 0);
        //     for (int y = 0; y < H; ++y)
        //         for (int x = 0; x < W; ++x) {
        //             if (!in[y * W + x]) continue;
        //             for (int dx = qMax(0, x - g); dx <= qMin(W - 1, x + g); ++dx) rows[y * W + dx] = 1;
        //         }
        //     for (int x = 0; x < W; ++x)
        //         for (int y = 0; y < H; ++y) {
        //             if (!rows[y * W + x]) continue;
        //             for (int dy = qMax(0, y - g); dy <= qMin(H - 1, y + g); ++dy) out[dy * W + x] = 1;
        //         }
        //     return out;
        // };
        // 2026-12-05 5:45 PM MST (George: "Why does the plus shaped arrow have white inside?"): a round grow by g, so a slanted gap
        // counts as wide as it really is (a square grow closed the slanted gaps between the move arrows' heads)
        auto grow = [W, H](const QVector<uchar> &in, int g) {
            QVector<uchar> out(W * H, 0);
            QVector<QPoint> disc;
            for (int dy = -g; dy <= g; ++dy)
                for (int dx = -g; dx <= g; ++dx)
                    if (dx * dx + dy * dy <= g * g) disc.append(QPoint(dx, dy));
            for (int y = 0; y < H; ++y)
                for (int x = 0; x < W; ++x) {
                    if (!in[y * W + x]) continue;
                    for (const QPoint &d : disc) {
                        const int nx = x + d.x(), ny = y + d.y();
                        if (nx >= 0 && nx < W && ny >= 0 && ny < H) out[ny * W + nx] = 1;
                    }
                }
            return out;
        };
        // const QVector<uchar> wall = grow(ink, r);
        // the inside for a bridging width g: every pixel the edge cannot reach without crossing the (bridged) symbol, less a rim of g
        // round the outside so the bridging leaves no white edge round the symbol
        auto insideFor = [&](int g) {
            const QVector<uchar> wall = grow(ink, g);
            QVector<uchar> outside(W * H, 0);
            QVector<int> todo;
            todo.reserve(W * H);
            auto seed = [&](int x, int y) { const int i = y * W + x; if (!wall[i] && !outside[i]) { outside[i] = 1; todo.append(i); } };
            for (int x = 0; x < W; ++x) { seed(x, 0); seed(x, H - 1); }
            for (int y = 0; y < H; ++y) { seed(0, y); seed(W - 1, y); }
            while (!todo.isEmpty()) {
                const int i = todo.takeLast();
                const int x = i % W, y = i / W;
                if (x > 0) seed(x - 1, y);
                if (x < W - 1) seed(x + 1, y);
                if (y > 0) seed(x, y - 1);
                if (y < H - 1) seed(x, y + 1);
            }
            QVector<uchar> far = grow(outside, g);
            for (int i = 0; i < W * H; ++i) far[i] = far[i] ? 0 : 1;   // now: inside
            return far;
        };
        // a narrow bridge (5%) for closed outlines; a wider one (8%) for dashed outlines (the marquee), kept only where it makes a
        // large inside (4% of the symbol or more), so the wider bridge does not whiten the small notches of a brush or a dropper
        QVector<uchar> inside = insideFor(r);
        // 2026-12-05 5:25 PM MST (George: "Why does the plus shaped arrow have white inside?"): the narrow bridge also closed the small
        // pockets between the move arrows' heads and their bar. An inside smaller than 1.5% of the symbol is a pocket, not an inside:
        // it stays clear.
        {
            QVector<uchar> seen(W * H, 0);
            QVector<int> part, todo;
            for (int start = 0; start < W * H; ++start) {
                // if (!inside[start] || seen[start]) continue;
                // 2026-12-05 5:40 PM MST: the parts are counted on the open pixels only (the symbol's own pixels joined every part into one)
                if (!inside[start] || ink[start] || seen[start]) continue;
                part.clear();
                todo.clear();
                todo.append(start);
                seen[start] = 1;
                while (!todo.isEmpty()) {
                    const int i = todo.takeLast();
                    part.append(i);
                    const int x = i % W, y = i / W;
                    const int next[4] = { x > 0 ? i - 1 : -1, x < W - 1 ? i + 1 : -1, y > 0 ? i - W : -1, y < H - 1 ? i + W : -1 };
                    // for (int n : next) if (n >= 0 && inside[n] && !seen[n]) { seen[n] = 1; todo.append(n); }
                    for (int n : next) if (n >= 0 && inside[n] && !ink[n] && !seen[n]) { seen[n] = 1; todo.append(n); }
                }
                if (part.size() < W * H * 0.015) for (int i : part) inside[i] = 0;
            }
        }
        {
            const QVector<uchar> wide = insideFor(qMax(r + 1, qRound(qMin(W, H) * 0.08)));
            QVector<uchar> seen(W * H, 0);
            QVector<int> part, todo;
            for (int start = 0; start < W * H; ++start) {
                // if (!wide[start] || seen[start]) continue;
                // 2026-12-05 5:40 PM MST (George: "Why does the plus shaped arrow have white inside?"): counted on the open pixels only;
                // with the symbol's own pixels the move arrows' four corners counted as one large inside
                if (!wide[start] || ink[start] || seen[start]) continue;
                part.clear();
                todo.clear();
                todo.append(start);
                seen[start] = 1;
                while (!todo.isEmpty()) {
                    const int i = todo.takeLast();
                    part.append(i);
                    const int x = i % W, y = i / W;
                    const int next[4] = { x > 0 ? i - 1 : -1, x < W - 1 ? i + 1 : -1, y > 0 ? i - W : -1, y < H - 1 ? i + W : -1 };
                    // for (int n : next) if (n >= 0 && wide[n] && !seen[n]) { seen[n] = 1; todo.append(n); }
                    for (int n : next) if (n >= 0 && wide[n] && !ink[n] && !seen[n]) { seen[n] = 1; todo.append(n); }
                }
                // if (part.size() >= W * H * 0.04) for (int i : part) inside[i] = 1;
                // 2026-12-05 5:40 PM MST: 10% (a dashed outline's inside is a quarter of the symbol or more; each corner of the move
                // arrows is about 5%)
                if (part.size() >= W * H * 0.10) for (int i : part) inside[i] = 1;
            }
        }
        QImage white(W, H, QImage::Format_ARGB32_Premultiplied);
        white.fill(Qt::transparent);
        bool any = false;
        for (int y = 0; y < H; ++y) {
            QRgb *line = reinterpret_cast<QRgb *>(white.scanLine(y));
            for (int x = 0; x < W; ++x) {
                const int i = y * W + x;
                // if (!far[i]) { line[x] = qRgba(255, 255, 255, 255); any = true; }
                if (inside[i]) { line[x] = qRgba(255, 255, 255, 255); any = true; }
            }
        }
        QPixmap result(W, H);
        result.fill(Qt::transparent);
        if (any) {
            QPainter q(&result);
            q.drawImage(0, 0, white);
            q.drawPixmap(0, 0, source);   // the symbol over its white inside (the white runs under the symbol's soft edge)
            q.end();
        } else {
            result = source;
        }
        krimbleCache.insert(key, result);
    }
    QPixmap out = krimbleCache.value(key);
    out.setDevicePixelRatio(dpr);
    return QIcon(out);
}

void KoToolBoxButton::paintEvent(QPaintEvent *event)
{
    const bool krimbleBrim = qApp->property("krimbleBrimstoneTheme").toBool();
    if (krimbleBrim) {
        // Brimstone theme: every tool is a raised gray box; the selected tool is pressed in (George, Nov 28 2026: "The toolbox should default to raised")
        krimblePaintRaisedBox(this, isDown() || isChecked());
    } else if (KrimbleToolboxIcons::buttonStyle() == 1 && !isChecked() /* && !qApp->property("krimbleNoRaisedButtons").toBool()   2026-12-04: the setting works in every theme */) {
        krimblePaintRaisedBox(this, isDown());
    }
    // The first version of the Raised style (near-white and near-black sides, a near-black outline), not used any more:
    const bool krimbleBW = qApp->property("krimbleBWTheme").toBool();
    const bool krimbleModern = qApp->property("krimbleModernTheme").toBool();
    const bool krimbleCharcoal = qApp->property("krimbleCharcoalTheme").toBool();
    if (isChecked() && krimbleCharcoal) {
        // Cat Grey: pure black selection; the existing light chiseled icon stays on top.
        QPainter painter(this);
        painter.fillRect(rect(), Qt::black);
    } else if (isChecked() && krimbleModern) {
        // Modern theme: the selected tool sits on a light gray rounded tile
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(Qt::NoPen);
        // painter.setBrush(qApp->property("krimbleModernLightTheme").toBool() ? QColor(205, 205, 205) : QColor(90, 90, 90));   // 2026-11-29: lighter tile in Light Modern
        // painter.drawRoundedRect(QRectF(rect()).adjusted(2, 2, -2, -2), 6, 6);
        // Krimble 2026-11-29 (George: "The selected tool in the modern Spectrum UI is an enlarged rounded box in a lighter grey.";
        // ref 1000445752.webp: a light gray tile #b0b0b0 nearly the whole cell, small rounded corners, the symbol dark on it):
        // the tile fills the cell less one unit on each side, corners 12% of its size
        // const QRectF tile = QRectF(rect()).adjusted(1, 1, -1, -1);
        // const qreal round = qMin(tile.width(), tile.height()) * 0.12;
        // Krimble 2026-11-30 12:25 MST (.86, George: "Note the enlarged lighter rounded box selection in the toolbox in the new Ps UI"
        // "we have a smaller than needed selection box for modern"): measured on his screenshot, the tile is 30 of a 36-pixel cell
        // (3 in from each side) and its corners 5 of 30. The cell is larger in Modern now (KoToolBox.cpp krimbleButtonMargin).
        const qreal inset = qMin(width(), height()) * 3.0 / 36.0;
        const QRectF tile = QRectF(rect()).adjusted(inset, inset, -inset, -inset);
        const qreal round = qMin(tile.width(), tile.height()) * 5.0 / 30.0;
        // painter.setBrush(qApp->property("krimbleModernLightTheme").toBool() ? QColor(200, 200, 200) : QColor(176, 176, 176));
        // 2026-11-30 1:05 PM MST (George: "I think the core is #2C2C2C and selection in toolbox is #A9A9A9. Icons are #DCDCDC." "Change dark modern to the new values if they're not already correct."): Dark Modern tile #A9A9A9; Light Modern unchanged
        // Light Modern and Dark Modern use the same high-contrast tile and geometry.
        painter.setBrush(QColor(0xa9, 0xa9, 0xa9));
        painter.drawRoundedRect(tile, round, round);
    } else if (isChecked() && !krimbleBrim) {
        QPainter painter(this);
        painter.fillRect(rect(), krimbleBW ? QColor(0, 0, 0) : QColor(16, 17, 28));
    }
    Q_UNUSED(event);
    {
        QStylePainter stylePainter(this);
        QStyleOptionToolButton opt;
        initStyleOption(&opt);
        if (!isDown()) opt.state &= ~QStyle::State_MouseOver;
        if (isChecked()) opt.state &= ~(QStyle::State_On | QStyle::State_Sunken | QStyle::State_Raised);
        // Krimble 2026-11-29 (ref 1000445752.webp): in Dark Modern the selected symbol is dark gray on its light tile
        if (krimbleModern && !krimbleCharcoal && !qApp->property("krimbleModernLightTheme").toBool() && isChecked() && !opt.icon.isNull()) {
            QPixmap pm = opt.icon.pixmap(opt.iconSize * devicePixelRatioF());
            pm.setDevicePixelRatio(devicePixelRatioF());
            QPixmap dark(pm.size());
            dark.setDevicePixelRatio(pm.devicePixelRatio());
            dark.fill(Qt::transparent);
            QPainter q(&dark);
            q.drawPixmap(0, 0, pm);
            q.setCompositionMode(QPainter::CompositionMode_SourceIn);
            // q.fillRect(QRect(0, 0, pm.width(), pm.height()), QColor(53, 53, 53));
            // 2026-11-30 1:05 PM MST (George: "I think the core is #2C2C2C and selection in toolbox is #A9A9A9. Icons are #DCDCDC." "Change dark modern to the new values if they're not already correct."): the symbol on the Dark Modern tile #242424 (his screenshot); Light Modern unchanged
            q.fillRect(QRect(0, 0, pm.width(), pm.height()), qApp->property("krimbleDarkModernTheme").toBool() ? QColor(0x24, 0x24, 0x24) : QColor(53, 53, 53));
            q.end();
            opt.icon = QIcon(dark);
        }
        // 2026-11-30 1:05 PM MST (George: "I think the core is #2C2C2C and selection in toolbox is #A9A9A9. Icons are #DCDCDC." "Change dark modern to the new values if they're not already correct."): in Dark Modern the unselected tool symbols are #DCDCDC (Silhouette icons only; Color icons keep their colors)
        if (qApp->property("krimbleDarkModernTheme").toBool() && !isChecked() && !KrimbleToolboxIcons::colorMode() && !opt.icon.isNull()) {
            QPixmap pm = opt.icon.pixmap(opt.iconSize * devicePixelRatioF());
            pm.setDevicePixelRatio(devicePixelRatioF());
            QPixmap ink(pm.size());
            ink.setDevicePixelRatio(pm.devicePixelRatio());
            ink.fill(Qt::transparent);
            QPainter q(&ink);
            q.drawPixmap(0, 0, pm);
            q.setCompositionMode(QPainter::CompositionMode_SourceIn);
            q.fillRect(QRect(0, 0, pm.width(), pm.height()), QColor(0xdc, 0xdc, 0xdc));
            q.end();
            opt.icon = QIcon(ink);
        }
        if (krimbleBW && isChecked() && !opt.icon.isNull()) {
            // Black and White theme: the selected tool is shown in reverse, a white symbol on black
            QPixmap pm = opt.icon.pixmap(opt.iconSize * devicePixelRatioF());
            pm.setDevicePixelRatio(devicePixelRatioF());
            QPixmap white(pm.size());
            white.setDevicePixelRatio(pm.devicePixelRatio());
            white.fill(Qt::transparent);
            QPainter q(&white);
            q.drawPixmap(0, 0, pm);
            q.setCompositionMode(QPainter::CompositionMode_SourceIn);
            q.fillRect(QRect(0, 0, pm.width(), pm.height()), Qt::white);
            q.end();
            opt.icon = QIcon(white);
        }
        // Krimble 2026-11-29 (ref 1000445791.png: "that version of the tool icons has a tiny black shadow edge above and light
        // shading"): in Charcoal every tool symbol is light gray, shaded top to bottom, with a black edge above
        // if (KrimbleCharcoal::on() && !opt.icon.isNull()) opt.icon = KrimbleCharcoal::chiselIcon(opt.icon, opt.iconSize, devicePixelRatioF());
        // 2026-12-06 2:40 PM MST ("Build the shadow icons."): Shadow icons give every theme the same look; outside Cat Grey the selected
        // tool keeps the theme's own symbol, since its tile can be light
        // if ((KrimbleCharcoal::on() || (KrimbleToolboxIcons::shadowMode() && !isChecked())) && !opt.icon.isNull()) opt.icon = KrimbleCharcoal::chiselIcon(opt.icon, opt.iconSize, devicePixelRatioF());
        // 2026-12-06 5:25 PM MST ("don't put shadows on the sparkles" / "why are those so low res???"): Shadow icons have their own drawing
        // (krimbleShadowIcon above); Cat Grey retains its chisel painter, with the same proportional shadow offset.
        if (KrimbleCharcoal::on() && !opt.icon.isNull()) {
            opt.icon = KrimbleCharcoal::chiselIcon(opt.icon, opt.iconSize, devicePixelRatioF(), true);
        } else if (KrimbleToolboxIcons::shadowMode() && !isChecked() && !opt.icon.isNull() && m_toolAction) {
            const QString name = m_krimbleIconOverride.isEmpty() ? m_toolAction->iconName() : m_krimbleIconOverride;
            const QIcon shadowSource = name == QStringLiteral("tool_contiguous_selection") ? KisIconUtils::loadIcon(QStringLiteral("tool_contiguous_selection_nosparkle")) : QIcon();
            opt.icon = krimbleShadowIcon(opt.icon, shadowSource, opt.iconSize, devicePixelRatioF());
        }
        // 2026-12-05 5:15 PM MST (George: "Do the white parts in the icons"): in Brimstone the inside of each symbol is white, as on the
        // old toolboxes (Silhouette symbols; Color symbols keep their own colors)
        if (krimbleBrim && !KrimbleToolboxIcons::colorMode() && !opt.icon.isNull()) opt.icon = krimbleWhiteFill(opt.icon, opt.iconSize, devicePixelRatioF());
        // 2026-12-28 05:26 MST (George: "And move the smudge icon 2 pixels to the left. It looks off center").
        // Offset only the displayed glyph on its existing transparent canvas, in physical pixels.
        // The original asset, icon size, cell geometry, and touch target remain unchanged.
        if (m_toolAction && m_toolAction->iconName() == QLatin1String("krita_tool_smudge") && !opt.icon.isNull()) {
            const qreal dpr = devicePixelRatioF();
            QPixmap pm = opt.icon.pixmap(opt.iconSize * dpr);
            if (!pm.isNull()) {
                pm.setDevicePixelRatio(1.0);
                QPixmap shifted(pm.size());
                shifted.fill(Qt::transparent);
                {
                    QPainter glyph(&shifted);
                    glyph.drawPixmap(-2, 0, pm);
                }
                shifted.setDevicePixelRatio(dpr);
                opt.icon = QIcon(shifted);
            }
        }
        stylePainter.drawComplexControl(QStyle::CC_ToolButton, opt);
    }
    // 2026-12-05 5:15 PM MST (George, Brimstone vs the old v4 and v6 toolboxes: "Do the white parts in the icons and the other changes."):
    // in Brimstone the tools sit in one block with thin black grid lines between them, as on the old toolboxes
    if (krimbleBrim) krimblePaintBWCell(this, 1);
    // Krimble 2026-11-29 (George, ref 1000445726.jpg: "Toolbox in black and white theme needs to look exactly like this."):
    // in Black and White every tool sits in a cell of a black grid
    if (krimbleBW) {
        QPainter grid(this);
        // KrimbleBW::paintCellLines(grid, QRectF(rect()));
        // 2026-11-30 10:15 MST (.86, George: "an outer black line and white interior to match the proportions of the old Mac
        // version. A frame."): no right line on the last tool of a row, so the grid stops at the white margin as on the old Mac
        bool lastInRow = true;
        if (parentWidget()) {
            Q_FOREACH (QToolButton *other, parentWidget()->findChildren<QToolButton*>(QString(), Qt::FindDirectChildrenOnly)) {
                if (other != this && other->isVisible() && other->y() == y() && other->x() > x()) { lastInRow = false; break; }
            }
        }
        // KrimbleBW::paintCellLines(grid, QRectF(rect()), !lastInRow);
        // 2026-12-01 (George, old Mac ref: "Black and white theme still has unfinished toolbar. It should look like this."):
        // the ref has every tool in a closed cell; the old rule left the first row with no top line, the first column with no
        // left line and the last column with no right line, so the grid was open on three sides
        Q_UNUSED(lastInRow);
        grid.end();
        krimblePaintBWCell(this);
    }
    if (m_krimbleLongPress) {
        QPainter mark(this);
        mark.setRenderHint(QPainter::Antialiasing, true);
        const qreal t = qMax<qreal>(5.0, qMin(width(), height()) * 0.16);
        const qreal e = qMax<qreal>(2.0, qMin(width(), height()) * 0.06);
        QPolygonF tri;
        tri << QPointF(width() - e, height() - e) << QPointF(width() - e - t, height() - e) << QPointF(width() - e, height() - e - t);
        mark.setPen(Qt::NoPen);
        mark.setBrush(QColor(215, 228, 255, 210));
        if (krimbleBW) mark.setBrush(isChecked() ? Qt::white : Qt::black);   // Krimble 2026-11-29: one-bit in Black and White
        if (krimbleBrim) mark.setBrush(Qt::black);   // 2026-12-05 5:15 PM MST (George: "Yes. Try to match as much as you can, please."): small and black, as on the old toolboxes
        mark.drawPolygon(tri);
    }
}
