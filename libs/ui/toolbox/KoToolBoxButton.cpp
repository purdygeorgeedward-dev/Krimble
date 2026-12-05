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

void KoToolBoxButton::krimblePaintRaisedBox(QWidget *widget, bool down)
{
    QPainter box(widget);
    box.setRenderHint(QPainter::Antialiasing, false);
    const QRect r = widget->rect().adjusted(1, 1, -1, -1);
    const QColor krimbleWindow = qApp->palette().color(QPalette::Window);
    const bool krimbleLight = krimbleWindow.lightness() > 150;
    // const QColor face = krimbleLight ? krimbleWindow.darker(108) : krimbleWindow.lighter(150);
    // 2026-12-04 (George, Dec 1: "Offer a raised button option that is agnostic and works with any theme, not just one."): the raised box is
    // drawn from the theme's own palette in every theme: face = Button, raised edges = Light (top, left) and Dark (right, bottom), swapped when pressed
    const QColor face = qApp->palette().color(QPalette::Button);
    const int t = qMax(2, qRound(qMin(r.width(), r.height()) * 0.075));
    box.fillRect(r, face);
    const int hiTop = krimbleLight ? 255 : 85;
    const int hiLeft = krimbleLight ? 170 : 40;
    // const QColor topTone    = down ? QColor(0, 0, 0, 90)            : QColor(255, 255, 255, hiTop);
    // const QColor leftTone   = down ? QColor(0, 0, 0, 55)            : QColor(255, 255, 255, hiLeft);
    // const QColor rightTone  = down ? QColor(255, 255, 255, hiLeft)  : QColor(0, 0, 0, 55);
    // const QColor bottomTone = down ? QColor(255, 255, 255, hiTop)   : QColor(0, 0, 0, 90);
    Q_UNUSED(hiTop); Q_UNUSED(hiLeft);
    // 2026-12-04: the theme's own light and dark shades (thememanager.cpp); palette Light is overridden on Android
    const QColor krimbleHi = qApp->property("krimbleRaisedHi").isValid() ? qApp->property("krimbleRaisedHi").value<QColor>() : qApp->palette().color(QPalette::Light);
    const QColor krimbleLo = qApp->property("krimbleRaisedLo").isValid() ? qApp->property("krimbleRaisedLo").value<QColor>() : qApp->palette().color(QPalette::Dark);
    const QColor topTone    = down ? krimbleLo : krimbleHi;
    const QColor leftTone   = down ? krimbleLo : krimbleHi;
    const QColor rightTone  = down ? krimbleHi : krimbleLo;
    const QColor bottomTone = down ? krimbleHi : krimbleLo;
    box.setPen(Qt::NoPen);
    QPolygon poly;
    poly << r.topLeft() << r.topRight() << QPoint(r.right() - t, r.top() + t) << QPoint(r.left() + t, r.top() + t);
    box.setBrush(topTone); box.drawPolygon(poly);
    poly.clear(); poly << r.topLeft() << QPoint(r.left() + t, r.top() + t) << QPoint(r.left() + t, r.bottom() - t) << r.bottomLeft();
    box.setBrush(leftTone); box.drawPolygon(poly);
    poly.clear(); poly << r.topRight() << r.bottomRight() << QPoint(r.right() - t, r.bottom() - t) << QPoint(r.right() - t, r.top() + t);
    box.setBrush(rightTone); box.drawPolygon(poly);
    poly.clear(); poly << r.bottomLeft() << QPoint(r.left() + t, r.bottom() - t) << QPoint(r.right() - t, r.bottom() - t) << r.bottomRight();
    box.setBrush(bottomTone); box.drawPolygon(poly);
}

// 2026-12-01 (George, old Mac ref: "Black and white theme still has unfinished toolbar. It should look like this."):
// a closed grid cell: every cell draws its right and bottom line, and also its left line when no tool sits to its left and
// its top line when no tool sits above it, so the lines meet into one grid, one line thick, closed on every side.
// Neighbours are looked for across all the toolbox's groups (the groups flow into one grid in Black and White, KoToolBoxLayout_p.h).
void KoToolBoxButton::krimblePaintBWCell(QToolButton *button)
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
    const int t = 2 * KrimbleBW::linePx(dpr);
    const QRect c = KrimbleBW::toPx(QRectF(button->rect()), dpr);
    p.setRenderHint(QPainter::Antialiasing, false);
    p.scale(1.0 / dpr, 1.0 / dpr);
    p.fillRect(QRect(c.left() + c.width() - t, c.top(), t, c.height()), Qt::black);
    p.fillRect(QRect(c.left(), c.top() + c.height() - t, c.width(), t), Qt::black);
    if (left) p.fillRect(QRect(c.left(), c.top(), t, c.height()), Qt::black);
    if (top) p.fillRect(QRect(c.left(), c.top(), c.width(), t), Qt::black);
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
        // Charcoal theme: the selected tool sits on a darker square
        QPainter painter(this);
        // painter.fillRect(rect(), QColor(40, 40, 40));
        // Krimble 2026-11-29 (George, ref 1000445791.png: "Match the shadow box style for charcoal theme."): a pressed-in box
        KrimbleCharcoal::paintSunkenBox(painter, QRectF(rect()));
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
        painter.setBrush(qApp->property("krimbleDarkModernTheme").toBool() ? QColor(0xa9, 0xa9, 0xa9) : (qApp->property("krimbleModernLightTheme").toBool() ? QColor(200, 200, 200) : QColor(176, 176, 176)));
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
        if (KrimbleCharcoal::on() && !opt.icon.isNull()) opt.icon = KrimbleCharcoal::chiselIcon(opt.icon, opt.iconSize, devicePixelRatioF());
        stylePainter.drawComplexControl(QStyle::CC_ToolButton, opt);
    }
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
        mark.drawPolygon(tri);
    }
}
