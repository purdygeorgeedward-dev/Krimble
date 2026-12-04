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
// #include "KrimbleAquaPaint.h"   (2026-12-01: no aqua)
#include "../KrimbleCyberTheme.h"

KoToolBoxButton::KoToolBoxButton(KoToolAction *toolAction, QWidget *parent)
    : QToolButton(parent)
    , m_toolAction(toolAction)
{
    setObjectName(m_toolAction->id());
    setCheckable(true);
    setAutoRaise(true);
    setIcon(KrimbleToolboxIcons::icon(m_toolAction->iconName()));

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
    if (m_krimbleLongPressFired) {
        m_krimbleLongPressFired = false;
        event->accept();
        return;
    }
    QToolButton::mouseReleaseEvent(event);
}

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
    setIcon(KrimbleToolboxIcons::icon(m_krimbleIconOverride.isEmpty() ? m_toolAction->iconName() : m_krimbleIconOverride));
    krimbleFitIconSize();
}

void KoToolBoxButton::krimbleFitIconSize()
{
    if (!m_toolAction) return;
    const bool picture = KrimbleToolboxIcons::colorMode() && !KrimbleToolboxIcons::grayMode() && KrimbleToolboxIcons::hasPicture(m_toolAction->iconName())
        && !(KrimbleToolboxIcons::iconStyle() == KrimbleToolboxIcons::Classic && KrimbleToolboxIcons::classicLineArt(m_toolAction->iconName()))
        && !(KrimbleToolboxIcons::iconStyle() == KrimbleToolboxIcons::Photorealistic && !KrimbleToolboxIcons::hasPhoto(m_toolAction->iconName())
             && KrimbleToolboxIcons::classicLineArt(m_toolAction->iconName()));
    if (picture) {
        const int side = qMin(width(), height());
        if (side < 8) return;
        if (!m_krimbleColorFit || iconSize() != m_krimbleSetIconSize) m_krimbleBaseIconSize = iconSize();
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
    if (styleSheet() != sheet) setStyleSheet(sheet);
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

static const int krimbleSelSteps = 72;
static const qreal krimbleSelOutline[krimbleSelSteps] = { 0.79, 0.78, 0.79, 0.80, 0.81, 0.84, 0.85, 0.85, 0.81, 0.66, 0.66, 0.69, 0.70, 0.73, 0.73, 0.69, 0.67, 0.66, 0.66, 0.68, 0.73, 0.76, 0.76, 0.74, 0.72, 0.68, 0.66, 0.66, 0.73, 0.81, 0.81, 0.81, 0.81, 0.81, 0.79, 0.76, 0.74, 0.73, 0.69, 0.69, 0.69, 0.71, 0.71, 0.71, 0.71, 0.75, 0.72, 0.73, 0.73, 0.79, 0.92, 0.96, 0.96, 0.94, 0.94, 0.94, 0.98, 0.99, 0.99, 0.94, 0.83, 0.73, 0.68, 0.70, 0.70, 0.84, 0.84, 0.84, 0.84, 0.83, 0.80, 0.79 };
static const qreal krimbleSelGlow[krimbleSelSteps] = { 0.27, 0.27, 0.28, 0.28, 0.29, 0.32, 0.34, 0.34, 0.29, 0.29, 0.66, 0.81, 0.88, 0.88, 0.75, 0.62, 0.50, 0.48, 0.48, 0.58, 0.78, 0.90, 0.93, 0.93, 0.79, 0.67, 0.57, 0.26, 0.26, 0.34, 0.35, 0.34, 0.34, 0.33, 0.32, 0.31, 0.31, 0.30, 0.30, 0.30, 0.30, 0.31, 0.32, 0.32, 0.20, 0.20, 0.37, 0.41, 0.41, 0.41, 0.41, 0.39, 0.39, 0.36, 0.36, 0.36, 0.39, 0.41, 0.42, 0.41, 0.43, 0.42, 0.42, 0.24, 0.24, 0.36, 0.36, 0.34, 0.31, 0.29, 0.29, 0.28 };

static QConicalGradient krimbleSelConical(const QPointF &center, const qreal *values, const std::function<QColor(qreal)> &color)
{
    QConicalGradient gradient(center, 0);
    for (int i = 0; i <= krimbleSelSteps; ++i) gradient.setColorAt(i / qreal(krimbleSelSteps), color(values[i % krimbleSelSteps]));
    return gradient;
}

static void krimbleMiterPen(QPainter &painter)
{
    QPen pen = painter.pen();
    pen.setJoinStyle(Qt::MiterJoin);
    painter.setPen(pen);
}

void KoToolBoxButton::krimblePaintRaisedBox(QWidget *widget, bool down)
{
    QPainter box(widget);
    box.setRenderHint(QPainter::Antialiasing, false);
    const QRect r = widget->rect().adjusted(1, 1, -1, -1);
    const QColor krimbleWindow = qApp->palette().color(QPalette::Window);
    const bool krimbleLight = KrimbleToolboxIcons::lightGray() || krimbleWindow.lightness() > 150;
    // const QColor face = KrimbleToolboxIcons::customFace() ? KrimbleToolboxIcons::lightGrayFace()
    // : (krimbleLight ? krimbleWindow.darker(108) : krimbleWindow.lighter(150));
    // 2026-12-04 (George, Dec 1: "Offer a raised button option that is agnostic and works with any theme, not just one."): the raised box is
    // drawn from the theme's own palette in every theme: face = Button, raised edges = Light (top, left) and Dark (right, bottom), swapped when pressed
    const QColor face = KrimbleToolboxIcons::customFace() ? KrimbleToolboxIcons::lightGrayFace() : qApp->palette().color(QPalette::Button);
    const int t = qMax(2, qRound(qMin(r.width(), r.height()) * 0.075));
    if (KrimbleToolboxIcons::glowFace()) KrimbleToolboxIcons::paintGlowTile(box, QRectF(r));
    else box.fillRect(r, face);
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

// 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so."): a closed grid cell: every cell draws its
// right and bottom line, and also its left line when no tool sits to its left and its top line when no tool sits above it, so the
// lines meet into one grid, one line thick, closed on every side. Neighbours are looked for across all the toolbox's groups.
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
    const int t = KrimbleBW::linePx(dpr);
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
    // 2026-12-04 (.85, from .86; George, Dec 1: "I'd also like to try the Brimstone theme concept again. The grey shaded buttons in toolbox would be ideal for that." Dec 4: "Go. Do it all."): every tool is a raised gray box, the selected tool pressed in
    // (George, Nov 28: "The toolbox should default to raised")
    const bool krimbleBrim = qApp->property("krimbleBrimstoneTheme").toBool();
    if (krimbleBrim) {
        krimblePaintRaisedBox(this, isDown() || isChecked());
    } else
    if (KrimbleToolboxIcons::buttonStyle() == 1 && !isChecked() /* && !qApp->property("krimbleNoRaisedButtons").toBool()   2026-12-04: the setting works in every theme */) {
        krimblePaintRaisedBox(this, isDown());
    } else if (KrimbleToolboxIcons::glowFace() && !isChecked()) {
        QPainter face(this);
        KrimbleToolboxIcons::paintGlowTile(face, QRectF(rect()).adjusted(2, 2, -2, -2));
    } else if (KrimbleToolboxIcons::customFace() && !isChecked()) {
        QPainter face(this);
        face.fillRect(rect().adjusted(1, 1, -1, -1), KrimbleToolboxIcons::lightGrayFace());
    }
    // if (isChecked()) {
    if (isChecked() && !krimbleBrim) {   // 2026-12-04: Brimstone draws its selected tool pressed in above
        QPainter painter(this);
        const qreal s = qMin(width(), height());
        if (qApp->property("krimbleCyberTheme").toBool()) {
            static const QImage led = krimbleCyberLed(1, 26, 26);
            painter.setRenderHint(QPainter::SmoothPixmapTransform);
            const qreal d = s * 1.1;
            painter.drawImage(QRectF(width() / 2.0 - d / 2.0, height() / 2.0 - d / 2.0, d, d), led);
        } else {
            // painter.fillRect(QRectF(rect()).adjusted(s * 0.05, s * 0.05, -s * 0.05, -s * 0.05), QColor(11, 135, 221));
            // Krimble 2026-11-29 (poo1: "Selection in toolbox should be dark or black."): a near-black flat square, the whole
            // button, as on fork-1.0.71 (QColor(16, 17, 28))
            // Krimble 2026-11-29 (from fork-1.0.71): Charcoal a darker square; Dark/Light Modern a light gray rounded tile nearly the
            // whole cell (George: "The selected tool in the modern Spectrum UI is an enlarged rounded box in a lighter grey.", ref 1000445752.webp)
            if (qApp->property("krimbleCharcoalTheme").toBool()) {
                // painter.fillRect(rect(), QColor(40, 40, 40));
                // Krimble 2026-11-29 (George, ref 1000445791.png: "Match the shadow box style for charcoal theme."): a pressed-in box
                KrimbleCharcoal::paintSunkenBox(painter, QRectF(rect()));
            } else if (qApp->property("krimbleModernTheme").toBool()) {
                painter.setRenderHint(QPainter::Antialiasing, true);
                painter.setPen(Qt::NoPen);
                // const QRectF tile = QRectF(rect()).adjusted(1, 1, -1, -1);
                // const qreal round = qMin(tile.width(), tile.height()) * 0.12;
                // 2026-12-01 (.85, from .86 f9b16883; George Nov 30 12:25 MST: "we have a smaller than needed selection box for modern"):
                // the tile is 30 of a 36-pixel cell (3 in from each side), corners 5 of 30
                const qreal inset = qMin(width(), height()) * 3.0 / 36.0;
                const QRectF tile = QRectF(rect()).adjusted(inset, inset, -inset, -inset);
                const qreal round = qMin(tile.width(), tile.height()) * 5.0 / 30.0;
                // painter.setBrush(qApp->property("krimbleModernLightTheme").toBool() ? QColor(200, 200, 200) : QColor(176, 176, 176));
                // 2026-11-30 1:05 PM MST (George: "I think the core is #2C2C2C and selection in toolbox is #A9A9A9. Icons are #DCDCDC." "Change dark modern to the new values if they're not already correct."): Dark Modern tile #A9A9A9; Light Modern unchanged
                painter.setBrush(qApp->property("krimbleDarkModernTheme").toBool() ? QColor(0xa9, 0xa9, 0xa9) : (qApp->property("krimbleModernLightTheme").toBool() ? QColor(200, 200, 200) : QColor(176, 176, 176)));
                painter.drawRoundedRect(tile, round, round);
            } else {
            // painter.fillRect(rect(), QColor(16, 17, 28));
            // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so."): pure black in Black and White
            painter.fillRect(rect(), qApp->property("krimbleBWTheme").toBool() ? QColor(0, 0, 0) : QColor(16, 17, 28));
            }
        }
    }
    Q_UNUSED(event);
    {
        QStylePainter stylePainter(this);
        QStyleOptionToolButton opt;
        initStyleOption(&opt);
        if (!isDown()) opt.state &= ~QStyle::State_MouseOver;
        if (isChecked()) opt.state &= ~(QStyle::State_On | QStyle::State_Sunken | QStyle::State_Raised);   // Krimble 2026-11-29: the style draws no frame over the dark square (as on the fork)
        // Krimble 2026-11-29 (ref 1000445752.webp): in Dark Modern the selected symbol is dark gray on its light tile
        if (isChecked() && qApp->property("krimbleModernTheme").toBool() && !qApp->property("krimbleCharcoalTheme").toBool()
                && !qApp->property("krimbleModernLightTheme").toBool() && !opt.icon.isNull()) {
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
        // 2026-11-30 1:05 PM MST (George: "I think the core is #2C2C2C and selection in toolbox is #A9A9A9. Icons are #DCDCDC." "Change dark modern to the new values if they're not already correct."): in Dark Modern the unselected tool symbols are #DCDCDC (one-color icon styles only; color styles keep their colors)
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
        if (isChecked() && qApp->palette().color(QPalette::Window).lightness() > 160 && !opt.icon.isNull()) {
            const qreal dpr = devicePixelRatioF();
            QPixmap white(opt.iconSize * dpr);
            white.fill(Qt::transparent);
            {
                QPainter wp(&white);
                opt.icon.paint(&wp, QRect(QPoint(0, 0), white.size()));
                wp.setCompositionMode(QPainter::CompositionMode_SourceIn);
                wp.fillRect(white.rect(), Qt::white);
            }
            white.setDevicePixelRatio(dpr);
            opt.icon = QIcon(white);
        }
        // Krimble 2026-11-29 (ref 1000445791.png: "that version of the tool icons has a tiny black shadow edge above and light
        // shading"): in Charcoal every tool symbol is light gray, shaded top to bottom, with a black edge above
        if (KrimbleCharcoal::on() && !opt.icon.isNull()) opt.icon = KrimbleCharcoal::chiselIcon(opt.icon, opt.iconSize, devicePixelRatioF());
        stylePainter.drawComplexControl(QStyle::CC_ToolButton, opt);
    }
    // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so."): in Black and White every tool sits
    // in a closed cell of one black grid (the selected symbol is already white on black: the window is light, above)
    const bool krimbleBW = qApp->property("krimbleBWTheme").toBool();
    if (krimbleBW) krimblePaintBWCell(this);
    if (m_krimbleLongPress) {
        QPainter mark(this);
        mark.setRenderHint(QPainter::Antialiasing, true);
        const qreal t = qMax<qreal>(5.0, qMin(width(), height()) * 0.16);
        const qreal e = qMax<qreal>(2.0, qMin(width(), height()) * 0.06);
        QPolygonF tri;
        tri << QPointF(width() - e, height() - e) << QPointF(width() - e - t, height() - e) << QPointF(width() - e, height() - e - t);
        mark.setPen(Qt::NoPen);
        mark.setBrush(QColor(215, 228, 255, 210));
        if (krimbleBW) mark.setBrush(isChecked() ? Qt::white : Qt::black);   // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so."): one-bit
        mark.drawPolygon(tri);
    }
}
