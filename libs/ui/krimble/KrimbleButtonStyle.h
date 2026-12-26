/*
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <QProxyStyle>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QStyleOption>
#include <QScrollBar>
#include <QPushButton>
#include <QToolButton>
#include <QDialog>
#include <QDialogButtonBox>
#include <QTextBoundaryFinder>
#include <QApplication>
#include <QMdiArea>
#include <QMenuBar>
#include <QMenu>
#include <QTabBar>
#include <QMap>
#include <QImage>
#include <QRegion>
#include "KrimbleBWLook.h"

class KrimbleButtonStyle : public QProxyStyle
{
public:
    explicit KrimbleButtonStyle(QStyle *base) : QProxyStyle(base) {}

    // 2026-11-30 12:45 MST (.86, Cat Grey, George's values from the regular Ps: "#9B9B9B Disabled toolbar icons"): in Cat Grey a
    // disabled icon is drawn in #9B9B9B (its shape and edges kept); other themes as before
    QPixmap generatedIconPixmap(QIcon::Mode mode, const QPixmap &pixmap, const QStyleOption *opt) const override
    {
        if (mode == QIcon::Disabled && qApp->property("krimbleCharcoalTheme").toBool() && !pixmap.isNull()) {
            QPixmap out(pixmap.size());
            out.setDevicePixelRatio(pixmap.devicePixelRatio());
            out.fill(Qt::transparent);
            QPainter p(&out);
            p.drawPixmap(0, 0, pixmap);
            p.setCompositionMode(QPainter::CompositionMode_SourceIn);
            p.fillRect(QRect(QPoint(0, 0), pixmap.size()), QColor(0x9b, 0x9b, 0x9b));
            p.end();
            return out;
        }
        return QProxyStyle::generatedIconPixmap(mode, pixmap, opt);
    }

    // 2026-12-05 4:22 PM MST (George, JPG export tab row: "anything that small should not be this new type of button for one thing.
    // Leave it the old square button."): small buttons keep the old square look, no pill. Small = a button on a tab bar or menu bar
    // (the tab row's scroll arrows), or a tool button that shows only an arrow, no words and no icon.
    static bool krimbleDirectionalButton(const QWidget *w)
    {
        if (!w) return false;
        if (w->property("krimbleDirectionalButton").toBool()) return true;
        const auto *t = qobject_cast<const QToolButton *>(w);
        if (!t || t->menu() || t->autoRaise() || t->arrowType() == Qt::NoArrow || !t->text().isEmpty()) return false;
        if (w->inherits("KoToolBoxButton")) return false;
        for (const QWidget *p = w->parentWidget(); p; p = p->parentWidget()) {
            if (p->inherits("KoToolBox") || p->inherits("KisColorSelectorNgDock")
                || qobject_cast<const QMenuBar *>(p) || qobject_cast<const QDialogButtonBox *>(p)) return false;
        }
        return true;
    }

    static bool krimbleSmall(const QWidget *w)
    {
        if (!w) return false;
        if (krimbleDirectionalButton(w)) return true;
        for (const QWidget *p = w->parentWidget(); p; p = p->parentWidget()) {
            if (p->inherits("QTabBar") || p->inherits("QMenuBar")) return true;
        }
        if (const QToolButton *t = qobject_cast<const QToolButton *>(w)) {
            if (t->arrowType() != Qt::NoArrow && t->text().isEmpty() && t->icon().isNull()) return true;
        }
        // 2026-12-05 4:25 PM MST (George: "If a button is very small, keep them small square beveled buttons. Don't convert to big
        // buttons."): a button that shows only an icon (no words) is very small too, and a button marked krimbleSmallButton (New
        // dialog's Save and Orientation, icon and name) keeps the old small square button as well. These skip the pill, its forced
        // 36 minimum height and extra width, and draw in the old square beveled look.
        // if (w->property("krimbleSmallButton").toBool()) return true;
        // 2026-12-06 9:30 PM MST (.90 list 3: "Square buttons look awful. Go back to rounded."): New dialog's Save and Orientation
        // (krimbleSmallButton) are rounded again, like Cancel and Create
        if (const QAbstractButton *b = qobject_cast<const QAbstractButton *>(w)) {
            const QToolButton *t = qobject_cast<const QToolButton *>(w);
            const bool iconOnly = !b->icon().isNull() && (b->text().isEmpty() || (t && t->toolButtonStyle() == Qt::ToolButtonIconOnly));
            if (iconOnly) return true;
        }
        return false;
    }

    // Preserve Qt's separate menu hit region and arrow. The custom pill
    // painter only draws a label and otherwise paints over that region.
    static bool krimbleMenuTool(const QWidget *w)
    {
        const auto *tool = qobject_cast<const QToolButton *>(w);
        return tool && tool->menu();
    }

    static bool krimbleHandles(const QWidget *w)
    {
        if (!w) return false;
        if (krimbleSmall(w) || krimbleMenuTool(w)) return false;   // 2026-12-05 4:22 PM MST (George: "Leave it the old square button.")
        if (!qobject_cast<const QPushButton *>(w)) {
            if (!qobject_cast<const QToolButton *>(w)) return false;
            bool inDialog = false;
            for (const QWidget *p = w->parentWidget(); p; p = p->parentWidget()) {
                if (qobject_cast<const QDialog *>(p)) { inDialog = true; break; }
            }
            if (!inDialog) return false;
        }
        if (w->inherits("KisColorButton") || w->inherits("KoColorPopupButton") || w->inherits("KoDualColorButton")) return false;
        for (const QWidget *p = w; p; p = p->parentWidget()) {
            if (p->inherits("KisColorSelectorNgDock")) return false;
        }
        return true;
    }

    // 2026-11-29 00:05 (George: "That's easier. Cleaner. Use that. Don't forget. Apply to all user interface components except the
    // color lab."): tool buttons outside dialogs get the same look: an outline, and the menu highlight blue when on or pressed.
    // Icon-only flat tool buttons (auto-raise) show no outline until they are on or pressed. Not the toolbox (its own flat
    // #0b87dd selection), not Color Lab, not color swatches, not tab bar and menu bar buttons.
    static bool krimbleHandlesPanelTool(const QWidget *w)
    {
        if (!w || !qobject_cast<const QToolButton *>(w)) return false;
        if (krimbleSmall(w) || krimbleMenuTool(w)) return false;   // 2026-12-05 4:22 PM MST (George: "Leave it the old square button.")
        if (krimbleHandles(w)) return false;
        if (w->inherits("KoToolBoxButton") || w->inherits("KisColorButton") || w->inherits("KoColorPopupButton") || w->inherits("KoDualColorButton")) return false;
        for (const QWidget *p = w->parentWidget(); p; p = p->parentWidget()) {
            if (p->inherits("KisColorSelectorNgDock") || p->inherits("QTabBar") || p->inherits("QMenuBar") || p->inherits("KoToolBox")) return false;
        }
        return true;
    }

    // 2026-11-30 10:55 MST (.86, George on the new-image dialog's small icons in wide ovals: "I also don't want buttons that are a wide
    // line around a tiny icon." "No oval. Just the icon."): a button that shows only an icon (no text) gets no outline in any theme. It
    // still shows the theme's pressed or on look while pressed or on, so a tap is seen. Color Lab is not touched (krimbleHandles skips it).
    static bool krimbleIconOnly(const QStyleOption *o)
    {
        if (const QStyleOptionButton *b = qstyleoption_cast<const QStyleOptionButton *>(o)) return b->text.isEmpty() && !b->icon.isNull();
        if (const QStyleOptionToolButton *t = qstyleoption_cast<const QStyleOptionToolButton *>(o))
            return !t->icon.isNull() && (t->toolButtonStyle == Qt::ToolButtonIconOnly || t->text.isEmpty());
        return false;
    }

    static bool krimbleShortButtonText(QString text)
    {
        text = text.trimmed();
        // A mnemonic ampersand is not printed; a doubled ampersand is one glyph.
        QString label;
        label.reserve(text.size());
        for (int i = 0; i < text.size(); ++i) {
            if (text.at(i) == QLatin1Char('&')) {
                if (i + 1 < text.size() && text.at(i + 1) == QLatin1Char('&')) ++i;
                else continue;
            }
            label.append(text.at(i));
        }
        if (label.isEmpty()) return false;
        QTextBoundaryFinder clusters(QTextBoundaryFinder::Grapheme, label);
        int count = 0;
        while (clusters.toNextBoundary() >= 0) {
            if (++count > 4) return false;
        }
        return count > 0;
    }

    static bool krimbleBorderlessSmallButton(const QWidget *w, const QStyleOption *o)
    {
        if (!w || !o || w->property("krimbleKeepOutline").toBool() || krimbleDirectionalButton(w)) return false;
        // Tab scroll arrows already have their own approved bevel below.
        if (qobject_cast<const QTabBar *>(w->parentWidget())) return false;
        const auto *push = qobject_cast<const QPushButton *>(w);
        const auto *tool = qobject_cast<const QToolButton *>(w);
        if ((!push && !tool) || w->inherits("KoToolBoxButton") || w->inherits("KisColorButton")
            || w->inherits("KoColorPopupButton") || w->inherits("KoDualColorButton")) return false;
        for (const QWidget *p = w->parentWidget(); p; p = p->parentWidget()) {
            if (p->inherits("KoToolBox") || p->inherits("KisColorSelectorNgDock")
                || qobject_cast<const QDialogButtonBox *>(p)) return false;
        }
        // A plain button may become Qt's auto-default just by taking focus;
        // don't let that bring back a frame on a small action like Copy.
        if (push && push->menu()) return false;
        if (krimbleIconOnly(o)) return true;
        if (tool && tool->arrowType() != Qt::NoArrow && tool->text().isEmpty()) return true;
        return krimbleShortButtonText(push ? push->text() : tool->text());
    }

    static bool krimbleSmallButtonActive(const QStyleOption *o)
    {
        return (o->state & State_Enabled) && (o->state & (State_On | State_Sunken));
    }

    // Same square bevel treatment as the existing Move tool's nudge controls.
    // Draw over the actual compact button rect, never a pill or oversized outline.
    static void krimblePaintDirectionalButton(QPainter *p, const QStyleOption *o)
    {
        QRect r = o->rect;
        const int side = qMin(r.width(), r.height());
        r.setSize(QSize(side, side));
        r.moveCenter(o->rect.center());
        const bool down = o->state & (State_Sunken | State_On);
        const QColor face = o->palette.color(QPalette::Button);
        const QColor hi = face.lighter(175), lo = face.darker(300), mid = face.darker(170);
        p->save();
        p->fillRect(r, face);
        const int b = qMin(3, qMin(r.width(), r.height()) / 2);
        for (int i = 0; i < b; ++i) {
            p->setPen(down ? lo : hi);
            p->drawLine(r.left() + i, r.top() + i, r.right() - i, r.top() + i);
            p->drawLine(r.left() + i, r.top() + i, r.left() + i, r.bottom() - i);
            p->setPen(down ? hi : (i == 0 ? lo : mid));
            p->drawLine(r.left() + i, r.bottom() - i, r.right() - i, r.bottom() - i);
            p->drawLine(r.right() - i, r.top() + i, r.right() - i, r.bottom() - i);
        }
        p->restore();
    }

    static void krimblePaintSmallButton(QPainter *p, const QStyleOption *o)
    {
        if (!(o->state & State_Enabled)) return;
        const bool active = krimbleSmallButtonActive(o);
        if (!active && !(o->state & (State_MouseOver | State_HasFocus))) return;
        QColor fill = o->palette.color(QPalette::Highlight);
        if (!active) fill.setAlpha((o->state & State_HasFocus) ? 85 : 45);
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(Qt::NoPen);
        p->setBrush(fill);
        p->drawRoundedRect(QRectF(o->rect).adjusted(2, 2, -2, -2), 4, 4);
        p->restore();
    }

    static void krimblePaintPill(QPainter *p, const QRectF &rect, bool selected, bool enabled, qreal dpr)
    {
        const qreal real = 1.0 / qMax<qreal>(1.0, dpr);
        const QRectF r = rect.adjusted(4.0 * real, 4.0 * real, -4.0 * real, -4.0 * real);
        if (r.width() < 2 || r.height() < 2) return;
        // rounded boxes: only the corners are rounded, not the sides (George, Nov 28 2026)
        // const qreal radius = qMin<qreal>(6.0, qMin(r.width(), r.height()) / 2.0);
        // 2026-11-29 00:01 (George: "Just make rounded rectangles."): a rounded rectangle, corner 10 units
        // const qreal radius = qMin<qreal>(10.0, qMin(r.width(), r.height()) / 4.0);
        // Krimble 2026-11-29 10:47 (George, after demos radius16/radius24/line3: "Yes. Perfect." "Both branches."): corner up
        // to 24, which gives full pill ends at normal button height. Same in fix-1.0.80's KrimbleScrollBarStyle.h.
        const qreal radius = qMin<qreal>(24.0, qMin(r.width(), r.height()) / 2.0);
        p->save();
        p->setRenderHint(QPainter::Antialiasing, true);
        p->setPen(Qt::NoPen);
        if (selected) {
            // for (int i = 4; i >= 1; --i) {
            // QColor c(70, 175, 225);
            // c.setAlpha(18 + (4 - i) * 22);
            // p->setBrush(c);
            // p->drawRoundedRect(r.adjusted(-i * real, -i * real, i * real, i * real), radius + i * real, radius + i * real);
            // }
            // QLinearGradient face(r.topLeft(), r.bottomLeft());
            // face.setColorAt(0.0, QColor(13, 135, 198));
            // face.setColorAt(0.49, QColor(9, 99, 157));
            // face.setColorAt(0.5, QColor(7, 65, 115));
            // face.setColorAt(1.0, QColor(0, 77, 129));
            // p->setBrush(face);
            // p->setPen(QPen(QColor(113, 226, 255), 2.0 * real));
            // p->drawRoundedRect(r, radius, radius);
            // 2026-11-29 00:03 (George: "Turn the shaded hilight into a flat darker blue."): flat, no glow, no gradient
            // p->setBrush(QColor(6, 72, 128));
            p->setBrush(QColor(0x0b, 0x87, 0xdd));   // 2026-11-29 00:04 (George: "Actually just match the menu hilight color."): #0b87dd
            p->setPen(Qt::NoPen);
            p->drawRoundedRect(r, radius, radius);
        } else {
            // const QColor window = qApp->palette().color(QPalette::Window);
            // QLinearGradient face(r.topLeft(), r.bottomLeft());
            // face.setColorAt(0.0, enabled ? window.lighter(118) : window);
            // face.setColorAt(1.0, enabled ? window.darker(135) : window.darker(115));
            // p->setBrush(face);
            // p->drawRoundedRect(r, radius, radius);
            // 2026-11-28 23:58 (build 83 list 4; George: "Go back and dig up the whole conversation we had about buttons. We did demo
            // images and everything and then you just shit out the worst buttons."): the look he approved on Nov 28
            // (preview buttons_colorlab_look.png, "Can you make all the flat unselected buttons match what we did with the buttons
            // in the previous work we just did?" "Yes"), which never made it into the code: Color Lab's unselected tab look,
            // a soft dark haze, the mockup gradient with a dark band at the bottom, a dark outline and a purple line inside the top.
            // for (int h = 3; h >= 1; --h) {
            // p->setBrush(QColor(4, 8, 20, 70 - h * 18));
            // p->drawRoundedRect(r.adjusted(-h * 0.7, -h * 0.7, h * 0.7, h * 0.7), radius + h * 0.7, radius + h * 0.7);
            // }
            // QLinearGradient face(r.topLeft(), r.bottomLeft());
            // face.setColorAt(0.00, QColor(44, 51, 73));
            // face.setColorAt(0.45, QColor(38, 44, 66));
            // face.setColorAt(0.80, QColor(32, 39, 58));
            // face.setColorAt(0.90, QColor(27, 33, 50));
            // face.setColorAt(1.00, QColor(14, 22, 35));
            // p->setBrush(face);
            // p->drawRoundedRect(r, radius, radius);
            // p->setBrush(Qt::NoBrush);
            // p->setPen(QPen(QColor(9, 17, 36), 2.0));
            // p->drawRoundedRect(r, radius, radius);
            // if (enabled) {
            // p->setPen(QPen(QColor(81, 87, 121), 1.3, Qt::SolidLine, Qt::RoundCap));
            // p->drawLine(QPointF(r.left() + radius + 2.0, r.top() + 2.2), QPointF(r.right() - radius - 2.0, r.top() + 2.2));
            // }
            // 2026-11-29 01:00 (George: "Those were the ColorLab buttons." — the look above is Color Lab's own; "Buttons are ugly shaded
            // shit with no bevels."): a rounded box in the theme's button color with a real bevel, light on the top and left,
            // shadow on the bottom and right, like the nudge buttons he called "Perfect". Shown to him as a demo first.
            // const QColor face = enabled ? qApp->palette().color(QPalette::Button) : qApp->palette().color(QPalette::Button).darker(115);
            // p->setBrush(face);
            // p->drawRoundedRect(r, radius, radius);
            // const qreal bw = 2.0 * real * 1.5;
            // QPainterPath outer; outer.addRoundedRect(r, radius, radius);
            // QPainterPath inner; inner.addRoundedRect(r.adjusted(bw, bw, -bw, -bw), qMax<qreal>(0.0, radius - bw), qMax<qreal>(0.0, radius - bw));
            // const QPainterPath ring = outer.subtracted(inner);
            // p->save();
            // p->setClipRect(QRectF(r.left(), r.top(), r.width(), r.height()));
            // QPainterPath upperLeft; upperLeft.moveTo(r.topLeft()); upperLeft.lineTo(r.topRight()); upperLeft.lineTo(r.right() - r.height() / 2.0, r.center().y()); upperLeft.lineTo(r.left() + r.height() / 2.0, r.center().y()); upperLeft.lineTo(r.bottomLeft()); upperLeft.closeSubpath();
            // p->setBrush(face.lighter(175));
            // p->drawPath(ring.intersected(upperLeft));
            // p->setBrush(face.darker(300));
            // p->drawPath(ring.subtracted(upperLeft));
            // p->restore();
            // 2026-11-29 00:02 (George: "Those look like shit. Forget it. Just use outlines. Forget the bevels."): an outline only
            const QColor line = qApp->palette().color(QPalette::ButtonText);
            QColor outline = line;
            outline.setAlpha(enabled ? 200 : 90);
            p->setBrush(Qt::NoBrush);
            // p->setPen(QPen(outline, 1.5));
            // p->drawRoundedRect(r.adjusted(0.75, 0.75, -0.75, -0.75), radius, radius);
            // Krimble 2026-11-29 10:47 (George: "Can we have thicker lines?" "Try 3." ... "Yes. Perfect."): outline 3 units
            p->setPen(QPen(outline, 3.0));
            p->drawRoundedRect(r.adjusted(1.5, 1.5, -1.5, -1.5), radius, radius);
        }
        p->restore();
    }

    static bool krimbleBW() { return qApp->property("krimbleBWTheme").toBool(); }
    static bool krimbleBrim() { return qApp->property("krimbleBrimstoneTheme").toBool(); }
    static bool krimbleModern() { return qApp->property("krimbleModernTheme").toBool(); }

    // the Modern theme: an outlined pill with no fill, a gray fill when pressed or on; the default button gets a heavier, lighter outline (George, Nov 28 2026, refs 1000445505-15)
    static void krimblePaintModern(QPainter *p, const QRectF &rect, bool down, bool isDefault)
    {
        const QRectF r = rect.adjusted(3.5, 3.5, -3.5, -3.5);
        if (r.width() < 6 || r.height() < 6) return;
        const qreal radius = r.height() / 2.0;
        p->save();
        p->setRenderHint(QPainter::Antialiasing, true);
        // Krimble 2026-11-29: Light Modern draws the same pill in dark lines on light
        const bool light = qApp->property("krimbleModernLightTheme").toBool();
        p->setPen(QPen(isDefault ? (light ? QColor(40, 40, 40) : QColor(230, 230, 230)) : (light ? QColor(110, 110, 110) : QColor(160, 160, 160)), isDefault ? 2.0 : 1.2));
        p->setBrush(down ? (light ? QColor(168, 168, 168) : QColor(80, 80, 80)) : QColor(Qt::transparent));
        p->drawRoundedRect(r, radius, radius);
        p->restore();
    }

    // the Brimstone theme: a gray raised box with a thin black line and a two-unit white and dark gray bevel, pressed in when down or on;
    // the default button gets an extra black line (George, Nov 28 2026, refs 1000445500-02)
    static void krimblePaintBrim(QPainter *p, const QRectF &rect, bool down, bool isDefault)
    {
        QRectF f = rect.adjusted(3, 3, -3, -3);
        if (f.width() < 6 || f.height() < 6) return;
        p->save();
        p->setRenderHint(QPainter::Antialiasing, false);
        if (isDefault) {
            p->setPen(QPen(Qt::black, 1));
            p->setBrush(Qt::NoBrush);
            p->drawRect(f.adjusted(-1.5, -1.5, 0.5, 0.5));
        }
        p->fillRect(f, QColor(192, 192, 192));
        const QColor hi = down ? QColor(128, 128, 128) : QColor(255, 255, 255);
        const QColor lo = down ? QColor(255, 255, 255) : QColor(128, 128, 128);
        const QRectF i = f.adjusted(1, 1, -1, -1);
        const qreal t = 2;
        p->fillRect(QRectF(i.left(), i.top(), i.width(), t), hi);
        p->fillRect(QRectF(i.left(), i.top(), t, i.height()), hi);
        p->fillRect(QRectF(i.left(), i.bottom() - t, i.width(), t), lo);
        p->fillRect(QRectF(i.right() - t, i.top(), t, i.height()), lo);
        p->setPen(QPen(Qt::black, 1));
        p->setBrush(Qt::NoBrush);
        p->drawRect(f.adjusted(0.5, 0.5, -0.5, -0.5));
        p->restore();
    }

    // the Black and White theme: a white rounded box with a thin black line, black when pressed or on; the default button gets a thick black ring (George, Nov 28 2026)
    static void krimblePaintBW(QPainter *p, const QRectF &rect, bool selected, bool isDefault, qreal dpr)
    {
        const qreal real = 1.0 / qMax<qreal>(1.0, dpr);
        QRectF r = rect.adjusted(4.0 * real, 4.0 * real, -4.0 * real, -4.0 * real);
        if (r.width() < 2 || r.height() < 2) return;
        p->save();
        p->setRenderHint(QPainter::Antialiasing, true);
        if (isDefault) {
            p->setPen(QPen(Qt::black, 3.0));
            p->setBrush(Qt::NoBrush);
            p->drawRoundedRect(r.adjusted(1.5, 1.5, -1.5, -1.5), 9, 9);
            r = r.adjusted(4.5, 4.5, -4.5, -4.5);
        }
        p->setPen(QPen(Qt::black, 1.0));
        p->setBrush(selected ? Qt::black : Qt::white);
        p->drawRoundedRect(r, 6, 6);
        p->restore();
    }

    // Krimble 2026-11-29 (George: "Stop using watchers." "move the menu look into the app style"): menus are drawn
    // here with the colors thememanager.cpp reads from the theme once (krimbleMenuBack, krimbleMenuText,
    // krimbleMenuSelected); the lines between a long menu's columns are drawn here too (no KrimbleMenuColumnDividers watcher).
    static bool krimbleOwnsMenu(const QWidget *w)
    {
        const QMenu *menu = qobject_cast<const QMenu *>(w);
        if (!menu || !qApp->property("krimbleMenuBack").value<QColor>().isValid()) return false;
        // Cat Grey's toolbox popup should use its normal light menu with dark ink.
        // Other dock menus retain their existing rendering.
        if (qApp->property("krimbleCharcoalTheme").toBool()
                && menu->property("krimbleToolboxContextMenu").toBool()) return true;
        return !(menu->parentWidget() && menu->parentWidget()->inherits("QDockWidget"));
    }
    static void krimblePaintMenuDividers(const QMenu *menu, QPainter *painter)
    {
        QMap<int, int> columns;
        Q_FOREACH (QAction *action, menu->actions()) {
            if (!action->isVisible()) continue;
            const QRect r = menu->actionGeometry(action);
            if (r.isEmpty()) continue;
            columns[r.left()] = qMax(columns.value(r.left(), r.right()), r.right());
        }
        if (columns.size() < 2) return;
        painter->save();
        painter->setPen(Qt::NoPen);
        const qreal thick = 1.0;
        const qreal height = menu->height();
        QMap<int, int>::const_iterator previous = columns.constBegin();
        for (QMap<int, int>::const_iterator it = columns.constBegin() + 1; it != columns.constEnd(); ++it, ++previous) {
            const qreal x = (previous.value() + 1 + it.key()) / 2.0 - thick / 2.0;
            painter->fillRect(QRectF(x - thick, 0, 2 * thick, height), QColor(0, 0, 0));
            painter->fillRect(QRectF(x + thick, 0, thick, height), QColor(255, 255, 255, 110));
        }
        painter->restore();
    }

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override
    {
        if (krimbleOwnsMenu(widget) && (element == PE_PanelMenu || element == PE_FrameMenu)) {
            if (element == PE_PanelMenu) painter->fillRect(option->rect, qApp->property("krimbleMenuBack").value<QColor>());
            // 2026-12-05 5:20 PM MST (George: "our menus and sub menus have no lines so when laid over each other they smush together."
            // "Yeah. Fix."): a line round every menu and submenu in the theme's menu edge color (thememanager.cpp krimbleMenuEdge).
            // Brimstone (George: "Gray with bevels would be better for the Brimstone menu bar." "And gray menus I think."): a raised
            // bevel two units wide, white top and left, black bottom and right.
            if (element == PE_FrameMenu) {
                const QRect r = option->rect;
                painter->save();
                painter->setRenderHint(QPainter::Antialiasing, false);
                // 2026-12-06 9:10 PM MST (.90 list 4: "Remove the line separating the menu title area from the menu." / "The line separating
                // the title area from the menu area."): a menu opened from the menu bar (krimbleBarMenu, KrimbleMenus.inc) has no top
                // edge, so the menu runs straight on from its title. Submenus and other menus keep all four edges.
                const bool krimbleNoTop = widget && widget->property("krimbleBarMenu").toBool();
                if (krimbleBrim()) {
                    // painter->fillRect(QRect(r.left(), r.top(), r.width(), 2), Qt::white);
                    if (!krimbleNoTop) painter->fillRect(QRect(r.left(), r.top(), r.width(), 2), Qt::white);
                    painter->fillRect(QRect(r.left(), r.top(), 2, r.height()), Qt::white);
                    painter->fillRect(QRect(r.left(), r.bottom() - 1, r.width(), 2), Qt::black);
                    painter->fillRect(QRect(r.right() - 1, r.top(), 2, r.height()), Qt::black);
                } else {
                    const QColor edge = qApp->property("krimbleMenuEdge").value<QColor>().isValid() ? qApp->property("krimbleMenuEdge").value<QColor>() : QColor(0, 0, 0);
                    // painter->setPen(QPen(edge, 0));
                    // painter->setBrush(Qt::NoBrush);
                    // // painter->drawRect(r.adjusted(0, 0, -1, -1));
                    // if (krimbleNoTop) {
                    //     const QRect e = r.adjusted(0, 0, -1, -1);
                    //     painter->drawLine(e.topLeft(), e.bottomLeft());
                    //     painter->drawLine(e.bottomLeft(), e.bottomRight());
                    //     painter->drawLine(e.bottomRight(), e.topRight());
                    // } else {
                    //     painter->drawRect(r.adjusted(0, 0, -1, -1));
                    // }
                    // 2026-12-07 5:12 PM MST (1.0.91 list 4, "3. Right."): the line was one screen pixel wide, a third of the open title's
                    // new side lines on the phone (thememanager.cpp), so it all but vanished where it met them. The line now fills the
                    // menu's whole 1 unit frame (PM_MenuPanelWidth), the same width as the title's lines, so the two run on as one.
                    painter->fillRect(QRect(r.left(), r.top(), 1, r.height()), edge);
                    painter->fillRect(QRect(r.right(), r.top(), 1, r.height()), edge);
                    painter->fillRect(QRect(r.left(), r.bottom(), r.width(), 1), edge);
                    if (!krimbleNoTop) painter->fillRect(QRect(r.left(), r.top(), r.width(), 1), edge);
                    // the open title's own side lines carry the line up into the title; along the rest of the menu's top, wherever
                    // the menu is wider than its title, the line runs across, so title and menu make one outline with no break
                    if (krimbleNoTop) {
                        const QMenu *menu = qobject_cast<const QMenu *>(widget);
                        QMenuBar *bar = menu ? qobject_cast<QMenuBar *>(menu->parentWidget()) : nullptr;
                        QAction *open = bar ? bar->activeAction() : nullptr;
                        if (open && open->menu() == menu) {
                            const QRect title = bar->actionGeometry(open);
                            const int left = bar->mapToGlobal(title.topLeft()).x() - menu->mapToGlobal(QPoint(0, 0)).x();
                            const int right = left + title.width() - 1;
                            if (left > r.left()) painter->fillRect(QRect(r.left(), r.top(), left - r.left() + 1, 1), edge);
                            if (right < r.right()) painter->fillRect(QRect(right, r.top(), r.right() - right + 1, 1), edge);
                        }
                    }
                }
                painter->restore();
            }
            return;
        }
        if (krimbleDirectionalButton(widget) && !qobject_cast<const QTabBar *>(widget->parentWidget())) {
            if (element == PE_FrameButtonTool) return;
            if (element == PE_PanelButtonCommand || element == PE_PanelButtonTool || element == PE_PanelButtonBevel) {
                krimblePaintDirectionalButton(painter, option);
                return;
            }
        }
        if (krimbleBorderlessSmallButton(widget, option)) {
            if (element == PE_FrameFocusRect || element == PE_FrameDefaultButton || element == PE_FrameButtonTool) return;
            if (element == PE_PanelButtonCommand || element == PE_PanelButtonTool || element == PE_PanelButtonBevel) {
                krimblePaintSmallButton(painter, option);
                return;
            }
        }
        // Longer/custom controls continue to use the existing theme treatment.
        if ((element == PE_PanelButtonCommand || element == PE_PanelButtonTool || element == PE_PanelButtonBevel || element == PE_FrameButtonTool)
                && krimbleHandles(widget) && krimbleIconOnly(option) && !(option->state & (State_Sunken | State_On))) {
            return;
        }
        if (krimbleModern() && (element == PE_PanelButtonCommand || element == PE_PanelButtonTool || element == PE_PanelButtonBevel || element == PE_FrameButtonTool)
                && krimbleHandles(widget)) {
            if (element == PE_FrameButtonTool) return;
            const QStyleOptionButton *b = qstyleoption_cast<const QStyleOptionButton *>(option);
            krimblePaintModern(painter, QRectF(option->rect), option->state & (State_Sunken | State_On), b && (b->features & QStyleOptionButton::DefaultButton));
            return;
        }
        if (krimbleBrim() && (element == PE_PanelButtonCommand || element == PE_PanelButtonTool || element == PE_PanelButtonBevel || element == PE_FrameButtonTool)
                && krimbleHandles(widget)) {
            if (element == PE_FrameButtonTool) return;
            const QStyleOptionButton *b = qstyleoption_cast<const QStyleOptionButton *>(option);
            krimblePaintBrim(painter, QRectF(option->rect), option->state & (State_Sunken | State_On), b && (b->features & QStyleOptionButton::DefaultButton));
            return;
        }
        if (krimbleBW() && (element == PE_PanelButtonCommand || element == PE_PanelButtonTool || element == PE_PanelButtonBevel || element == PE_FrameButtonTool)
                && krimbleHandles(widget)) {
            if (element == PE_FrameButtonTool) return;
            const QStyleOptionButton *b = qstyleoption_cast<const QStyleOptionButton *>(option);
            krimblePaintBW(painter, QRectF(option->rect), option->state & (State_Sunken | State_On),
                           b && (b->features & QStyleOptionButton::DefaultButton), widget ? widget->devicePixelRatioF() : 1.0);
            return;
        }
        if ((element == PE_PanelButtonCommand || element == PE_PanelButtonTool || element == PE_PanelButtonBevel || element == PE_FrameButtonTool)
                && krimbleHandles(widget)) {
            if (element == PE_FrameButtonTool) return;
            const bool selected = option->state & (State_Sunken | State_On);
            const bool enabled = option->state & State_Enabled;
            krimblePaintPill(painter, QRectF(option->rect), selected, enabled, widget ? widget->devicePixelRatioF() : 1.0);
            return;
        }
        // Krimble 2026-12-08 (1.0.91 list 9: "And more bevel on triangle buttons."): the tab row's scroll buttons (the triangles at the
        // right end of the tabs in Preferences, New and the image tabs) were drawn by the base style with a thin 1-unit edge. They are
        // drawn here with a 2-unit bevel: light top and left, dark bottom and right (swapped while pressed), in the same light and dark
        // the scroll bar buttons use (the face made lighter 150 and darker 230). Chicago keeps its own black and white buttons.
        if ((element == PE_PanelButtonTool || element == PE_FrameButtonTool) && !krimbleBW() && !krimbleBrim()
                && widget && widget->parentWidget() && qobject_cast<const QTabBar *>(widget->parentWidget())) {
            if (element == PE_FrameButtonTool) return;
            const bool pressed = option->state & (State_Sunken | State_On);
            // the face is the scroll bar handle's color (Window lighter 135), as the scroll bar buttons ("Directional buttons need bevels
            // and should match handle.", Dec 6); the Button color was nearly as dark as the band behind it, so no bevel could show
            const QColor handle = option->palette.color(QPalette::Window).lighter(135);
            const QColor face = pressed ? handle.darker(130) : handle;
            const QColor light = face.lighter(150);
            const QColor dark = face.darker(230);
            const QRect r = option->rect;
            painter->save();
            painter->fillRect(r, face);
            const int w = 2;
            painter->fillRect(QRect(r.left(), r.top(), r.width(), w), pressed ? dark : light);
            painter->fillRect(QRect(r.left(), r.top(), w, r.height()), pressed ? dark : light);
            painter->fillRect(QRect(r.left(), r.bottom() - w + 1, r.width(), w), pressed ? light : dark);
            painter->fillRect(QRect(r.right() - w + 1, r.top(), w, r.height()), pressed ? light : dark);
            painter->restore();
            return;
        }
        if (element == PE_FrameFocusRect && krimbleHandles(widget)) return;
        // Krimble 2026-11-29 (poo1: "Directional triangles on buttons for sliding tabs should be larger."): the tab bar's
        // scroll arrows are drawn here as solid triangles filling 60% of the button
        if ((element == PE_IndicatorArrowLeft || element == PE_IndicatorArrowRight || element == PE_IndicatorArrowUp || element == PE_IndicatorArrowDown)
                && widget && widget->parentWidget() && qobject_cast<const QTabBar *>(widget->parentWidget())) {
            const QRectF b = QRectF(widget->rect());
            // const qreal t = qMin(b.width(), b.height()) * 0.60;
            // Krimble 2026-12-01 (George, .85 c66ebcb: "7. Make triangles smaller in tabbed image UI."): 35% of the button (was 60%), both versions
            const qreal t = qMin(b.width(), b.height()) * 0.35;
            const QPointF c = b.center();
            QPolygonF tri;
            if (element == PE_IndicatorArrowLeft) tri << QPointF(c.x() - t * 0.45, c.y()) << QPointF(c.x() + t * 0.45, c.y() - t / 2) << QPointF(c.x() + t * 0.45, c.y() + t / 2);
            else if (element == PE_IndicatorArrowRight) tri << QPointF(c.x() + t * 0.45, c.y()) << QPointF(c.x() - t * 0.45, c.y() - t / 2) << QPointF(c.x() - t * 0.45, c.y() + t / 2);
            else if (element == PE_IndicatorArrowUp) tri << QPointF(c.x(), c.y() - t * 0.45) << QPointF(c.x() - t / 2, c.y() + t * 0.45) << QPointF(c.x() + t / 2, c.y() + t * 0.45);
            else tri << QPointF(c.x(), c.y() + t * 0.45) << QPointF(c.x() - t / 2, c.y() - t * 0.45) << QPointF(c.x() + t / 2, c.y() - t * 0.45);
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            painter->setPen(Qt::NoPen);
            QColor arrow = option->palette.color(QPalette::ButtonText);
            if (!(option->state & State_Enabled)) arrow.setAlpha(90);
            painter->setBrush(arrow);
            painter->drawPolygon(tri);
            painter->restore();
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }

    // Krimble 2026-11-29 (George: "Handle LENGTH half the track." "make sure the track is darker than the handle
    // and put a bevel on the handles. We did this in .80 already."): every scroll bar is drawn here, set once in the
    // app style. No arrows; the handle is half the track long; the track is darker than the handle; the handle has
    // a bevel and ridges like .80's.
    // static int krimbleScrollExtent() { return 20; }
    // Krimble 2026-11-29 (build 84 list item 2, poo1: "Scroll bar is too thin"): 4 units wider, 24
    static int krimbleScrollExtent() { return 24; }

    int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr, const QWidget *widget = nullptr) const override
    {
        if (metric == PM_ScrollBarExtent) return krimbleScrollExtent();
        // Krimble 2026-11-29 (poo1: "X in image tab is too small, hard to hit with fingertip."): tab close button 26 units
        // (Qt's default is 16)
        if (metric == PM_TabCloseIndicatorWidth || metric == PM_TabCloseIndicatorHeight) return 26;
        // if (metric == PM_MenuPanelWidth && krimbleOwnsMenu(widget)) return 0;
        // 2026-12-05 5:20 PM MST (George: "our menus and sub menus have no lines" "Yeah. Fix."): room for the menu line (Brimstone's bevel 2)
        if (metric == PM_MenuPanelWidth && krimbleOwnsMenu(widget)) return krimbleBrim() ? 2 : 1;
        return QProxyStyle::pixelMetric(metric, option, widget);
    }

    QRect subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl sc, const QWidget *widget = nullptr) const override
    {
        if (control == CC_ScrollBar) {
            if (const QStyleOptionSlider *s = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
                // George, Nov 29 2026: "Put them back" (the buttons at the ends of the track)
                const bool vertical = s->orientation == Qt::Vertical;
                const QRect whole = s->rect;
                const int button = qMin(vertical ? whole.width() : whole.height(), (vertical ? whole.height() : whole.width()) / 3);
                const QRect subLine = vertical ? QRect(whole.left(), whole.top(), whole.width(), button) : QRect(whole.left(), whole.top(), button, whole.height());
                const QRect addLine = vertical ? QRect(whole.left(), whole.bottom() - button + 1, whole.width(), button) : QRect(whole.right() - button + 1, whole.top(), button, whole.height());
                const QRect r = vertical ? whole.adjusted(0, button, 0, -button) : whole.adjusted(button, 0, -button, 0);
                const int track = vertical ? r.height() : r.width();
                const int range = s->maximum - s->minimum;
                // const int len = range > 0 ? track / 2 : track;
                // Krimble 2026-11-29 (George, ref 1000445749.jpg, "All"): in Black and White the scroll box is a small square,
                // as on the old Mac; other themes keep the handle at half the track
                // const int len = range > 0 ? (krimbleBW() ? qMin(track, vertical ? whole.width() : whole.height()) : track / 2) : track;
                // 2026-12-06 9:15 PM MST (.90 list 6: "The scrollbars sometimes have too much space on the track to move a very small distance.
                // I think that happened because I changed the rule for their length. Restore previous way."): the handle's length follows how
                // much of the content shows again (Qt's own rule: page / (range + page) of the track), never shorter than the bar is thick.
                // Black and White keeps its small square box.
                const int thick = vertical ? whole.width() : whole.height();
                int len = track;
                if (range > 0) {
                    if (krimbleBW()) {
                        len = qMin(track, thick);
                    } else {
                        const qint64 page = qMax(1, s->pageStep);
                        len = int(qint64(track) * page / (qint64(range) + page));
                        len = qBound(qMin(track, thick), len, track);
                    }
                }
                const int start = range > 0 ? sliderPositionFromValue(s->minimum, s->maximum, s->sliderPosition, track - len, s->upsideDown) : 0;
                const QRect slider = vertical ? QRect(r.left(), r.top() + start, r.width(), len) : QRect(r.left() + start, r.top(), len, r.height());
                switch (sc) {
                case SC_ScrollBarGroove: return r;
                case SC_ScrollBarSlider: return slider;
                // case SC_ScrollBarAddLine:
                // case SC_ScrollBarSubLine: return QRect();
                case SC_ScrollBarAddLine: return addLine;
                case SC_ScrollBarSubLine: return subLine;
                case SC_ScrollBarSubPage: return vertical ? QRect(r.left(), r.top(), r.width(), slider.top() - r.top()) : QRect(r.left(), r.top(), slider.left() - r.left(), r.height());
                case SC_ScrollBarAddPage: return vertical ? QRect(r.left(), slider.bottom() + 1, r.width(), r.bottom() - slider.bottom()) : QRect(slider.right() + 1, r.top(), r.right() - slider.right(), r.height());
                default: break;
                }
            }
        }
        return QProxyStyle::subControlRect(control, option, sc, widget);
    }

    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget = nullptr) const override
    {
        // Krimble 2026-11-29 (George, ref 1000445749.jpg, "All"): the Black and White scroll bar is the old Mac one: a white bar
        // with a black frame, a boxed hollow arrow at each end, the 50% dot-pattern gray in between, a small white square box.
        // All lines on whole screen pixels (KrimbleBWLook.h).
        if (control == CC_ScrollBar && krimbleBW()) {
            if (const QStyleOptionSlider *s = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
                const bool vertical = s->orientation == Qt::Vertical;
                const QRectF whole(s->rect);
                const QRectF sub(subControlRect(CC_ScrollBar, s, SC_ScrollBarSubLine, widget));
                const QRectF add(subControlRect(CC_ScrollBar, s, SC_ScrollBarAddLine, widget));
                const QRectF groove(subControlRect(CC_ScrollBar, s, SC_ScrollBarGroove, widget));
                const bool active = (s->state & State_Enabled) && s->maximum > s->minimum;
                // KrimbleBW::paintFrame(*painter, whole, Qt::white);
                // if (active) KrimbleBW::paintDither(*painter, groove);
                // KrimbleBW::paintFrame(*painter, sub, (s->activeSubControls & SC_ScrollBarSubLine) && (s->state & State_Sunken) ? QColor(Qt::black) : QColor(Qt::white));
                // KrimbleBW::paintFrame(*painter, add, (s->activeSubControls & SC_ScrollBarAddLine) && (s->state & State_Sunken) ? QColor(Qt::black) : QColor(Qt::white));
                // KrimbleBW::paintScrollArrow(*painter, sub, vertical ? 0 : 2);
                // KrimbleBW::paintScrollArrow(*painter, add, vertical ? 1 : 3);
                // if (active) KrimbleBW::paintFrame(*painter, QRectF(subControlRect(CC_ScrollBar, s, SC_ScrollBarSlider, widget)), Qt::white);
                // 2026-12-05 1:55 AM MST (George, 1.0.88: "In black and white theme the black lines in the toolbox should be thicker." "I think the lines of the scrollbar could be thicker."): every scroll bar frame two units wide
                KrimbleBW::paintFrame(*painter, whole, Qt::white, 2);
                if (active) KrimbleBW::paintDither(*painter, groove);
                KrimbleBW::paintFrame(*painter, sub, (s->activeSubControls & SC_ScrollBarSubLine) && (s->state & State_Sunken) ? QColor(Qt::black) : QColor(Qt::white), 2);
                KrimbleBW::paintFrame(*painter, add, (s->activeSubControls & SC_ScrollBarAddLine) && (s->state & State_Sunken) ? QColor(Qt::black) : QColor(Qt::white), 2);
                KrimbleBW::paintScrollArrow(*painter, sub, vertical ? 0 : 2);
                KrimbleBW::paintScrollArrow(*painter, add, vertical ? 1 : 3);
                if (active) KrimbleBW::paintFrame(*painter, QRectF(subControlRect(CC_ScrollBar, s, SC_ScrollBarSlider, widget)), Qt::white, 2);
                return;
            }
        }
        if (control == CC_ScrollBar) {
            if (const QStyleOptionSlider *s = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
                const QColor window = s->palette.color(QPalette::Window);
                const QColor trackColor = window.darker(170);
                const QColor handleColor = window.lighter(135);
                const QColor light = handleColor.lighter(150);
                const QColor dark = handleColor.darker(230);
                painter->save();
                painter->fillRect(s->rect, trackColor);
                // {
                //     // the end buttons, drawn by the base style as before
                //     QStyleOptionSlider ends(*s);
                //     ends.subControls = s->subControls & (SC_ScrollBarAddLine | SC_ScrollBarSubLine);
                //     if (ends.subControls) QProxyStyle::drawComplexControl(CC_ScrollBar, &ends, painter, widget);
                // }
                // 2026-12-05 5:35 PM MST (George, New dialog screenshot: "The little triangles in this image are too small."): the base
                // style drew its own small arrow picture in the end buttons. The end buttons are drawn here: the button face with a line
                // in the track color, darker while pressed, and a solid triangle half the button's width in the button text color.
                for (const SubControl end : { SC_ScrollBarSubLine, SC_ScrollBarAddLine }) {
                    if (!(s->subControls & end)) continue;
                    const QRectF r = QRectF(subControlRect(CC_ScrollBar, s, end, widget));
                    if (r.isEmpty()) continue;
                    const bool pressed = (s->activeSubControls & end) && (s->state & State_Sunken);
                    // const QColor face = s->palette.color(QPalette::Button);
                    // 2026-12-06 9:20 PM MST (.90 list 5: "Directional buttons need bevels and should match handle."): the end buttons take the
                    // handle's color, and their bevel is drawn with the handle's light and dark (below)
                    const QColor face = handleColor;
                    painter->fillRect(r, trackColor);
                    painter->fillRect(r.adjusted(1, 1, -1, -1), pressed ? face.darker(130) : face);
                    // 2026-12-06 6:25 PM MST ("Scroll buttons need bevel, bigger triangles." / "1. Yes"): a bevel on each end button, like the handle's
                    // (light top and left, dark bottom and right; swapped while pressed)
                    {
                        const QColor faceNow = pressed ? face.darker(130) : face;
                        // const QColor bevelLight = faceNow.lighter(150);
                        // const QColor bevelDark = faceNow.darker(230);
                        // 2026-12-06 9:20 PM MST (.90 list 5, "should match handle"): the handle's own bevel colors
                        const QColor bevelLight = pressed ? faceNow.lighter(150) : light;
                        const QColor bevelDark = pressed ? faceNow.darker(230) : dark;
                        const QRectF bevel = r.adjusted(1.5, 1.5, -1.5, -1.5);
                        painter->save();
                        painter->setRenderHint(QPainter::Antialiasing, false);
                        painter->setPen(QPen(pressed ? bevelDark : bevelLight, 1));
                        painter->drawLine(bevel.topLeft(), bevel.topRight());
                        painter->drawLine(bevel.topLeft(), bevel.bottomLeft());
                        painter->setPen(QPen(pressed ? bevelLight : bevelDark, 1));
                        painter->drawLine(bevel.bottomLeft(), bevel.bottomRight());
                        painter->drawLine(bevel.topRight(), bevel.bottomRight());
                        painter->restore();
                    }
                    const bool vertical = s->orientation == Qt::Vertical;
                    const bool back = end == SC_ScrollBarSubLine;
                    // const qreal t = qMin(r.width(), r.height()) * 0.5;
                    // 2026-12-06 6:25 PM MST ("Scroll buttons need bevel, bigger triangles." / "1. Yes"): the triangle is 70% of the button's width (was 50%)
                    // const qreal t = qMin(r.width(), r.height()) * 0.7;
                    // 2026-12-06 6:57 PM MST ("The top triangles look best.", the before picture): back to 50%; the bevel stays
                    const qreal t = qMin(r.width(), r.height()) * 0.5;
                    const QPointF c = r.center();
                    QPolygonF tri;
                    if (vertical && back) tri << QPointF(c.x(), c.y() - t * 0.45) << QPointF(c.x() - t / 2, c.y() + t * 0.45) << QPointF(c.x() + t / 2, c.y() + t * 0.45);
                    else if (vertical) tri << QPointF(c.x(), c.y() + t * 0.45) << QPointF(c.x() - t / 2, c.y() - t * 0.45) << QPointF(c.x() + t / 2, c.y() - t * 0.45);
                    else if (back) tri << QPointF(c.x() - t * 0.45, c.y()) << QPointF(c.x() + t * 0.45, c.y() - t / 2) << QPointF(c.x() + t * 0.45, c.y() + t / 2);
                    else tri << QPointF(c.x() + t * 0.45, c.y()) << QPointF(c.x() - t * 0.45, c.y() - t / 2) << QPointF(c.x() - t * 0.45, c.y() + t / 2);
                    QColor arrow = s->palette.color(QPalette::ButtonText);
                    if (!(s->state & State_Enabled)) arrow.setAlpha(90);
                    painter->save();
                    painter->setRenderHint(QPainter::Antialiasing, true);
                    painter->setPen(Qt::NoPen);
                    painter->setBrush(arrow);
                    painter->drawPolygon(tri);
                    painter->restore();
                }
                if (s->maximum > s->minimum) {
                    // const QRectF h = QRectF(subControlRect(CC_ScrollBar, s, SC_ScrollBarSlider, widget)).adjusted(1, 1, -1, -1);
                    // 2026-12-05 1:00 AM MST (George, 1.0.88 list: "Make the scrollbars a couple of pixels thinner so more track is visible on
                    // the sides."): the handle stands 3 in from the track's sides (was 1), so 2 more of the track shows on each side of it;
                    // along the track it keeps 1
                    const bool krimbleVerticalBar = s->orientation == Qt::Vertical;
                    // const QRectF h = QRectF(subControlRect(CC_ScrollBar, s, SC_ScrollBarSlider, widget))
                    //                      .adjusted(krimbleVerticalBar ? 3 : 1, krimbleVerticalBar ? 1 : 3, krimbleVerticalBar ? -3 : -1, krimbleVerticalBar ? -1 : -3);
                    // 2026-12-06 9:23 PM MST (.90 list 1: "The track area above and below horizontal scrollbar are too thick."): on a horizontal
                    // bar the handle stands 2 in from the track's top and bottom (was 3); vertical bars keep 3
                    const QRectF h = QRectF(subControlRect(CC_ScrollBar, s, SC_ScrollBarSlider, widget))
                                         .adjusted(krimbleVerticalBar ? 3 : 1, krimbleVerticalBar ? 1 : 2, krimbleVerticalBar ? -3 : -1, krimbleVerticalBar ? -1 : -2);
                    painter->fillRect(h, handleColor);
                    const QRectF b = h.adjusted(0.5, 0.5, -0.5, -0.5);
                    painter->setPen(QPen(light, 1));
                    painter->drawLine(b.topLeft(), b.topRight());
                    painter->drawLine(b.topLeft(), b.bottomLeft());
                    painter->setPen(QPen(dark, 1));
                    painter->drawLine(b.bottomLeft(), b.bottomRight());
                    painter->drawLine(b.topRight(), b.bottomRight());
                    const bool vertical = s->orientation == Qt::Vertical;
                    // const qreal gap = 3.0;
                    // const int ridges = qMax(2, qMin(12, int((vertical ? h.height() : h.width()) * 0.25 / gap)));
                    // George, Nov 29 2026: "Put ridges on 2/3rds of the handle."
                    // const int ridges = qMax(2, int((vertical ? h.height() : h.width()) * 2.0 / 3.0 / gap));
                    // George, Nov 29 2026: "The ridges look weird. Reduce the ridges to half the handle."
                    // const int ridges = qMax(2, int((vertical ? h.height() : h.width()) * 0.5 / gap));
                    // const qreal across = (vertical ? h.width() : h.height()) * 0.55;
                    // const QPointF c = h.center();
                    // for (int i = 0; i < ridges; ++i) {
                    // const qreal off = (i - (ridges - 1) / 2.0) * gap;
                    // if (vertical) {
                    // const qreal y = qRound(c.y() + off);
                    // painter->setPen(QPen(light, 1));
                    // painter->drawLine(QPointF(c.x() - across / 2, y), QPointF(c.x() + across / 2, y));
                    // painter->setPen(QPen(dark, 1));
                    // painter->drawLine(QPointF(c.x() - across / 2, y + 1), QPointF(c.x() + across / 2, y + 1));
                    // } else {
                    // const qreal x = qRound(c.x() + off);
                    // painter->setPen(QPen(light, 1));
                    // painter->drawLine(QPointF(x, c.y() - across / 2), QPointF(x, c.y() + across / 2));
                    // painter->setPen(QPen(dark, 1));
                    // painter->drawLine(QPointF(x + 1, c.y() - across / 2), QPointF(x + 1, c.y() + across / 2));
                    // }
                    // }
                    // George, Nov 29 2026: "It looks like the Doppler effect." "Yes" (space the ridges by whole screen pixels):
                    // every ridge is a light line and a dark line, each one whole device pixel step thick, so all ridges look the same.
                    const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;
                    const int px = qMax(1, qRound(dpr));          // one line, in device pixels
                    const int stepPx = 3 * px;                     // light, dark, space
                    const qreal lengthPx = (vertical ? h.height() : h.width()) * dpr;
                    const int ridges = qMax(2, int(lengthPx * 0.5 / stepPx));
                    const qreal acrossPx = qRound((vertical ? h.width() : h.height()) * 0.55 * dpr);
                    const qreal centreAlong = qRound(((vertical ? h.center().y() : h.center().x()) * dpr) - ridges * stepPx / 2.0);
                    const qreal centreAcross = qRound(((vertical ? h.center().x() : h.center().y()) * dpr) - acrossPx / 2.0);
                    painter->setRenderHint(QPainter::Antialiasing, false);
                    painter->save();
                    painter->scale(1.0 / dpr, 1.0 / dpr);   // draw in whole device pixels
                    for (int i = 0; i < ridges; ++i) {
                        const int along = int(centreAlong) + i * stepPx;
                        const int a0 = int(centreAcross);
                        const int span = int(acrossPx);
                        if (vertical) {
                            painter->fillRect(QRect(a0, along, span, px), light);
                            painter->fillRect(QRect(a0, along + px, span, px), dark);
                        } else {
                            painter->fillRect(QRect(along, a0, px, span), light);
                            painter->fillRect(QRect(along + px, a0, px, span), dark);
                        }
                    }
                    painter->restore();
                }
                painter->restore();
                return;
            }
        }
        if (control == CC_TitleBar && qApp->property("krimbleVenusTheme").toBool()) {
            if (const auto *t = qstyleoption_cast<const QStyleOptionTitleBar *>(option)) {
                // Keep Qt's existing title-bar controls and their hit rectangles. Repaint only the title area.
                QProxyStyle::drawComplexControl(control, option, painter, widget);
                QRegion titleArea(t->rect);
                const QStyle::SubControl gadgets[] = {
                    SC_TitleBarMinButton, SC_TitleBarMaxButton, SC_TitleBarNormalButton,
                    SC_TitleBarCloseButton, SC_TitleBarContextHelpButton,
                    SC_TitleBarShadeButton, SC_TitleBarUnshadeButton
                };
                for (QStyle::SubControl gadget : gadgets) {
                    if (t->subControls.testFlag(gadget))
                        titleArea -= QRegion(subControlRect(CC_TitleBar, t, gadget, widget));
                }
                const QRect sysMenu = subControlRect(CC_TitleBar, t, SC_TitleBarSysMenu, widget);
                if (t->subControls.testFlag(SC_TitleBarSysMenu) && t->icon.isNull()) titleArea -= QRegion(sysMenu);
                painter->save();
                painter->setClipRegion(titleArea, Qt::IntersectClip);
                painter->fillRect(t->rect, QColor(0, 0, 128));
                if (t->subControls.testFlag(SC_TitleBarSysMenu) && !t->icon.isNull()) {
                    const int iconSize = qMin(qMin(sysMenu.width(), sysMenu.height()), pixelMetric(PM_SmallIconSize, t, widget));
                    if (iconSize > 0) {
                        const QRect iconRect(sysMenu.center() - QPoint(iconSize / 2, iconSize / 2), QSize(iconSize, iconSize));
                        t->icon.paint(painter, iconRect);
                    }
                }
                const QRect label = subControlRect(CC_TitleBar, t, SC_TitleBarLabel, widget).adjusted(2, 0, -2, 0);
                painter->setPen(Qt::white);
                painter->drawText(label, Qt::AlignVCenter | Qt::AlignLeft,
                    t->fontMetrics.elidedText(t->text, Qt::ElideRight, qMax(0, label.width())));
                painter->restore();
                return;
            }
        }
        if (control == CC_TitleBar && krimbleBrim()) {
            // the Brimstone theme: a navy title bar, the title in white, a gray system box at the left and arrow boxes at the right
            if (const QStyleOptionTitleBar *t = qstyleoption_cast<const QStyleOptionTitleBar *>(option)) {
                const QRect r = t->rect;
                const int h = r.height();
                painter->save();
                painter->fillRect(r, QColor(0, 0, 128));
                QFont f = painter->font();
                f.setBold(true);
                painter->setFont(f);
                painter->setPen(Qt::white);
                painter->drawText(r.adjusted(h, 0, -2 * h, 0), Qt::AlignCenter, t->text);
                const QRect sys(r.left(), r.top(), h, h);
                krimblePaintBrim(painter, QRectF(sys).adjusted(-3, -3, 3, 3), false, false);
                painter->fillRect(QRect(sys.left() + h / 4, sys.center().y() - 1, h / 2, 3), Qt::white);
                painter->setPen(Qt::black);
                painter->drawRect(QRect(sys.left() + h / 4, sys.center().y() - 1, h / 2, 3));
                const QRect up(r.right() - h + 1, r.top(), h, h), dn(r.right() - 2 * h + 1, r.top(), h, h);
                krimblePaintBrim(painter, QRectF(up).adjusted(-3, -3, 3, 3), false, false);
                krimblePaintBrim(painter, QRectF(dn).adjusted(-3, -3, 3, 3), false, false);
                painter->setBrush(Qt::black);
                painter->setPen(Qt::NoPen);
                painter->drawPolygon(QPolygon() << QPoint(up.center().x(), up.top() + h / 3) << QPoint(up.left() + h / 4, up.bottom() - h / 3) << QPoint(up.right() - h / 4, up.bottom() - h / 3));
                painter->drawPolygon(QPolygon() << QPoint(dn.center().x(), dn.bottom() - h / 3) << QPoint(dn.left() + h / 4, dn.top() + h / 3) << QPoint(dn.right() - h / 4, dn.top() + h / 3));
                painter->restore();
                return;
            }
        }
        if (control == CC_TitleBar && krimbleBW()) {
            // the Black and White theme: a white title bar with thin black stripes, the title on a white plate in the middle, a close box at the left
            if (const QStyleOptionTitleBar *t = qstyleoption_cast<const QStyleOptionTitleBar *>(option)) {
                const QRect r = t->rect;
                painter->save();
                painter->fillRect(r, Qt::white);
                // painter->setPen(QPen(Qt::black, 0));
                // for (int y = r.top() + 3; y < r.bottom() - 2; y += 2) painter->drawLine(r.left() + 3, y, r.right() - 3, y);
                // Krimble 2026-11-29 ("Use real pixels." "Check black and white grips."): stripes on whole screen pixels
                KrimbleBW::paintStripes(*painter, QRectF(r).adjusted(3, 0, -3, 0));
                const int tw = painter->fontMetrics().horizontalAdvance(t->text) + 16;
                const QRect plate(r.center().x() - tw / 2, r.top(), tw, r.height());
                painter->fillRect(plate, Qt::white);
                painter->setPen(Qt::black);
                painter->drawText(plate, Qt::AlignCenter, t->text);
                const QRect box(r.left() + 8, r.center().y() - 5, 11, 11);
                painter->fillRect(box.adjusted(-2, 0, 2, 0), Qt::white);
                painter->drawRect(box);
                painter->drawLine(r.bottomLeft(), r.bottomRight());
                painter->restore();
                return;
            }
        }
        if (control == CC_ToolButton && krimbleDirectionalButton(widget)
                && !qobject_cast<const QTabBar *>(widget->parentWidget()) && !krimbleMenuTool(widget)) {
            if (const auto *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option)) {
                krimblePaintDirectionalButton(painter, tb);
                QStyleOptionToolButton label(*tb);
                label.state &= ~(State_Raised | State_MouseOver | State_AutoRaise | State_HasFocus);
                drawControl(CE_ToolButtonLabel, &label, painter, widget);
                return;
            }
        }
        if (control == CC_ToolButton && krimbleBorderlessSmallButton(widget, option) && !krimbleMenuTool(widget)) {
            if (const auto *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option)) {
                krimblePaintSmallButton(painter, tb);
                QStyleOptionToolButton label(*tb);
                if (krimbleSmallButtonActive(tb)) {
                    label.palette.setColor(QPalette::ButtonText, tb->palette.color(QPalette::HighlightedText));
                }
                label.state &= ~(State_Sunken | State_On | State_Raised | State_MouseOver | State_HasFocus);
                drawControl(CE_ToolButtonLabel, &label, painter, widget);
                return;
            }
        }
        if (control == CC_ToolButton && krimbleHandles(widget)) {
            if (const QStyleOptionToolButton *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option)) {
                QStyleOptionToolButton copy(*tb);
                const bool selected = tb->state & (State_Sunken | State_On);
                // 2026-11-30 11:45 MST (.86, George: "Let me see what it looks like as a button with icon and name together." Then: "The
                // buttons are good."): an icon-and-name tool button keeps its icon inside the rounded outline. The label moves in from both
                // ends by a quarter of the height, the room sizeFromContents already adds (h / 2).
                if (tb->toolButtonStyle == Qt::ToolButtonTextBesideIcon && !tb->text.isEmpty()) {
                    const int needs = tb->fontMetrics.size(Qt::TextShowMnemonic, tb->text).width()
                        + (tb->icon.isNull() ? 0 : tb->iconSize.width() + 4) + 8;
                    const int spare = qMax(0, tb->rect.width() - needs);
                    const int inset = qMin(tb->rect.height() / 4, spare / 2);
                    copy.rect.adjust(inset, 0, -inset, 0);
                }
                // 2026-11-30 10:55 MST (.86, George: "No oval. Just the icon."): an icon-only tool button in a dialog is just its icon until pressed or on
                if (!selected && krimbleIconOnly(tb)) {
                    copy.state &= ~(State_Sunken | State_On | State_Raised | State_MouseOver | State_AutoRaise | State_HasFocus);
                    drawControl(CE_ToolButtonLabel, &copy, painter, widget);
                    return;
                }
                if (krimbleModern()) {
                    krimblePaintModern(painter, QRectF(tb->rect), selected, false);
                    copy.state &= ~(State_Sunken | State_On | State_Raised | State_MouseOver | State_AutoRaise | State_HasFocus);
                    drawControl(CE_ToolButtonLabel, &copy, painter, widget);
                    return;
                }
                if (krimbleBrim()) {
                    krimblePaintBrim(painter, QRectF(tb->rect), selected, false);
                    copy.state &= ~(State_Sunken | State_On | State_Raised | State_MouseOver | State_AutoRaise | State_HasFocus);
                    drawControl(CE_ToolButtonLabel, &copy, painter, widget);
                    return;
                }
                if (krimbleBW()) {
                    krimblePaintBW(painter, QRectF(tb->rect), selected, false, widget ? widget->devicePixelRatioF() : 1.0);
                    copy.state &= ~(State_Sunken | State_On | State_Raised | State_MouseOver | State_AutoRaise | State_HasFocus);
                    if (selected) copy.palette.setColor(QPalette::ButtonText, Qt::white);
                    drawControl(CE_ToolButtonLabel, &copy, painter, widget);
                    return;
                }
                krimblePaintPill(painter, QRectF(tb->rect), selected, tb->state & State_Enabled, widget ? widget->devicePixelRatioF() : 1.0);
                copy.state &= ~(State_Sunken | State_On | State_Raised | State_MouseOver | State_AutoRaise | State_HasFocus);
                drawControl(CE_ToolButtonLabel, &copy, painter, widget);
                return;
            }
        }
        if (control == CC_ToolButton && krimbleHandlesPanelTool(widget)) {
            if (const QStyleOptionToolButton *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option)) {
                const bool selected = tb->state & (State_Sunken | State_On);
                const bool flat = tb->state & State_AutoRaise;
                // if (selected || !flat) {
                // 2026-11-30 10:55 MST (.86, George: "No oval. Just the icon."): an icon-only panel button shows no outline until pressed or on, like a flat one
                if (selected || (!flat && !krimbleIconOnly(tb))) {
                    krimblePaintPill(painter, QRectF(tb->rect), selected, tb->state & State_Enabled, widget ? widget->devicePixelRatioF() : 1.0);
                }
                QStyleOptionToolButton copy(*tb);
                copy.state &= ~(State_Sunken | State_On | State_Raised | State_MouseOver | State_AutoRaise | State_HasFocus);
                if (selected) copy.palette.setColor(QPalette::ButtonText, Qt::white);
                drawControl(CE_ToolButtonLabel, &copy, painter, widget);
                return;
            }
        }
        QProxyStyle::drawComplexControl(control, option, painter, widget);
    }

    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override
    {
        if ((element == CE_MenuItem || element == CE_MenuEmptyArea) && krimbleOwnsMenu(widget)) {
            const QMenu *menu = qobject_cast<const QMenu *>(widget);
            if (element == CE_MenuItem) {
                if (const QStyleOptionMenuItem *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
                    if (mi->menuItemType == QStyleOptionMenuItem::Separator) {
                        const int y = mi->rect.center().y();
                        // painter->fillRect(QRect(mi->rect.left() + 6, y, mi->rect.width() - 12, 1), QColor(0, 0, 0));
                        // painter->fillRect(QRect(mi->rect.left() + 6, y + 1, mi->rect.width() - 12, 1), QColor(255, 255, 255, 110));
                        // 2026-12-05 5:20 PM MST (George: "And gray menus I think."): Brimstone's divider is the gray and white groove
                        painter->fillRect(QRect(mi->rect.left() + 6, y, mi->rect.width() - 12, 1), krimbleBrim() ? QColor(128, 128, 128) : QColor(0, 0, 0));
                        painter->fillRect(QRect(mi->rect.left() + 6, y + 1, mi->rect.width() - 12, 1), krimbleBrim() ? QColor(255, 255, 255) : QColor(255, 255, 255, 110));
                    } else {
                        QStyleOptionMenuItem item(*mi);
                        const QColor back = qApp->property("krimbleMenuBack").value<QColor>();
                        const QColor text = qApp->property("krimbleMenuText").value<QColor>().isValid() ? qApp->property("krimbleMenuText").value<QColor>() : item.palette.color(QPalette::Text);
                        const bool selected = (item.state & State_Selected) && (item.state & State_Enabled);
                        if (selected) painter->fillRect(item.rect, qApp->property("krimbleMenuSelected").value<QColor>());
                        // const QColor ink = selected ? QColor(255, 255, 255) : text;
                        // 2026-11-30 12:10 MST (.86, George: "the charcoal theme has dark menus that are unreadable"): white words on a dark
                        // highlight, black words on a light one (Charcoal's light blue), so the hovered item stays readable in every theme
                        const QColor highlight = qApp->property("krimbleMenuSelected").value<QColor>();
                        const QColor ink = selected ? (highlight.lightness() > 160 ? QColor(0, 0, 0) : QColor(255, 255, 255)) : text;
                        for (QPalette::ColorRole role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText, QPalette::HighlightedText}) item.palette.setColor(QPalette::Active, role, ink), item.palette.setColor(QPalette::Inactive, role, ink);
                        item.palette.setColor(QPalette::Window, back);
                        item.palette.setColor(QPalette::Button, back);
                        // 2026-11-30 12:15 MST (.86, George: "the charcoal theme has dark menus that are unreadable and everything looks
                        // ghosted."): the app picks light icons for a dark theme, and on a light menu (Charcoal) they faded into the
                        // paper. On a light menu in a dark theme, the gray parts of each icon take the words' color; colored parts stay.
                        if (!item.icon.isNull() && back.lightness() > 160 && qApp->palette().color(QPalette::Window).lightness() < 128) {
                            const int side = proxy()->pixelMetric(PM_SmallIconSize, &item, widget);
                            QImage img = item.icon.pixmap(QSize(side, side), (item.state & State_Enabled) ? QIcon::Normal : QIcon::Disabled)
                                             .toImage().convertToFormat(QImage::Format_ARGB32);
                            const QColor iconInk = (item.state & State_Enabled) ? ink : item.palette.color(QPalette::Disabled, QPalette::Text);
                            for (int y = 0; y < img.height(); ++y) {
                                QRgb *line = reinterpret_cast<QRgb *>(img.scanLine(y));
                                for (int x = 0; x < img.width(); ++x) {
                                    const QColor c = QColor::fromRgba(line[x]);
                                    if (qAlpha(line[x]) && c.hsvSaturation() < 60) line[x] = qRgba(iconInk.red(), iconInk.green(), iconInk.blue(), qAlpha(line[x]));
                                }
                            }
                            item.icon = QIcon(QPixmap::fromImage(img));   // the image keeps the pixmap's device pixel ratio
                        }
                        item.state &= ~State_Selected;
                        QProxyStyle::drawControl(element, &item, painter, widget);
                    }
                }
            } else {
                QProxyStyle::drawControl(element, option, painter, widget);
            }
            if (menu) krimblePaintMenuDividers(menu, painter);
            return;
        }
        if (element == CE_PushButtonLabel && krimbleBorderlessSmallButton(widget, option) && krimbleSmallButtonActive(option)) {
            if (const auto *button = qstyleoption_cast<const QStyleOptionButton *>(option)) {
                QStyleOptionButton label(*button);
                label.palette.setColor(QPalette::ButtonText, button->palette.color(QPalette::HighlightedText));
                QProxyStyle::drawControl(element, &label, painter, widget);
                return;
            }
        }
        if (element == CE_PushButtonLabel && krimbleBW() && krimbleHandles(widget) && (option->state & (State_Sunken | State_On))) {
            if (const QStyleOptionButton *b = qstyleoption_cast<const QStyleOptionButton *>(option)) {
                QStyleOptionButton copy(*b);
                copy.palette.setColor(QPalette::ButtonText, Qt::white);
                QProxyStyle::drawControl(element, &copy, painter, widget);
                return;
            }
        }
        QProxyStyle::drawControl(element, option, painter, widget);
    }

    QSize sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size, const QWidget *widget = nullptr) const override
    {
        QSize s = QProxyStyle::sizeFromContents(type, option, size, widget);
        // if (type == CT_Menu && krimbleOwnsMenu(widget)) return s + QSize(12, 16);   // was the sheet's QMenu padding-right 12, padding-bottom 16
        // 2026-12-07 3:38 PM MST (1.0.91 list 6: "Menu selections don't reach right edge. Are menus padded? Bottoms too long. Bulk on right
        // edge for no reason."): yes, they were padded, 12 at the right and 16 at the bottom, outside the rows. The 12 now goes into every
        // row, so long names still fit and the highlight runs to the right edge; the bottom keeps 2, just clear of the edge line.
        if (type == CT_Menu && krimbleOwnsMenu(widget)) return s + QSize(0, 2);
        if (type == CT_MenuItem && krimbleOwnsMenu(widget)) return s + QSize(12, 0);
        if (type == CT_MdiControls && widget && qobject_cast<const QMdiArea *>(widget)) {
            if (QMenuBar *bar = widget->window()->findChild<QMenuBar *>()) {
                const int h = bar->fontMetrics().height() + 8;
                return QSize(3 * h, h);
            }
        }
        if ((type == CT_PushButton || type == CT_ToolButton) && krimbleHandles(widget)) {
            if (krimbleBorderlessSmallButton(widget, option)) return s.expandedTo(QSize(36, 36));
            const int h = qMax(s.height(), 36);
            s.setHeight(h);
            s.setWidth(qMax(s.width() + h / 2, h + h / 2));
        }
        return s;
    }
};
