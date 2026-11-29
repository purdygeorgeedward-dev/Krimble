/*
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <QProxyStyle>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QStyleOption>
#include <QPushButton>
#include <QToolButton>
#include <QDialog>
#include <QApplication>
#include <QMdiArea>
#include <QMenuBar>

class KrimbleButtonStyle : public QProxyStyle
{
public:
    explicit KrimbleButtonStyle(QStyle *base) : QProxyStyle(base) {}

    static bool krimbleHandles(const QWidget *w)
    {
        if (!w) return false;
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
        if (krimbleHandles(w)) return false;
        if (w->inherits("KoToolBoxButton") || w->inherits("KisColorButton") || w->inherits("KoColorPopupButton") || w->inherits("KoDualColorButton")) return false;
        for (const QWidget *p = w->parentWidget(); p; p = p->parentWidget()) {
            if (p->inherits("KisColorSelectorNgDock") || p->inherits("QTabBar") || p->inherits("QMenuBar") || p->inherits("KoToolBox")) return false;
        }
        return true;
    }

    static void krimblePaintPill(QPainter *p, const QRectF &rect, bool selected, bool enabled, qreal dpr)
    {
        const qreal real = 1.0 / qMax<qreal>(1.0, dpr);
        const QRectF r = rect.adjusted(4.0 * real, 4.0 * real, -4.0 * real, -4.0 * real);
        if (r.width() < 2 || r.height() < 2) return;
        // rounded boxes: only the corners are rounded, not the sides (George, Nov 28 2026)
        // const qreal radius = qMin<qreal>(6.0, qMin(r.width(), r.height()) / 2.0);
        // 2026-11-29 00:01 (George: "Just make rounded rectangles."): a rounded rectangle, corner 10 units
        const qreal radius = qMin<qreal>(10.0, qMin(r.width(), r.height()) / 4.0);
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
            p->setPen(QPen(outline, 1.5));
            p->drawRoundedRect(r.adjusted(0.75, 0.75, -0.75, -0.75), radius, radius);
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
        p->setPen(QPen(isDefault ? QColor(230, 230, 230) : QColor(160, 160, 160), isDefault ? 2.0 : 1.2));
        p->setBrush(down ? QColor(80, 80, 80) : QColor(Qt::transparent));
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

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override
    {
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
        if (element == PE_FrameFocusRect && krimbleHandles(widget)) return;
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }

    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget = nullptr) const override
    {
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
                painter->setPen(QPen(Qt::black, 0));
                for (int y = r.top() + 3; y < r.bottom() - 2; y += 2) painter->drawLine(r.left() + 3, y, r.right() - 3, y);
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
        if (control == CC_ToolButton && krimbleHandles(widget)) {
            if (const QStyleOptionToolButton *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option)) {
                QStyleOptionToolButton copy(*tb);
                const bool selected = tb->state & (State_Sunken | State_On);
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
                if (selected || !flat) {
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
        if (type == CT_MdiControls && widget && qobject_cast<const QMdiArea *>(widget)) {
            if (QMenuBar *bar = widget->window()->findChild<QMenuBar *>()) {
                const int h = bar->fontMetrics().height() + 8;
                return QSize(3 * h, h);
            }
        }
        if ((type == CT_PushButton || type == CT_ToolButton) && krimbleHandles(widget)) {
            const int h = qMax(s.height(), 36);
            s.setHeight(h);
            s.setWidth(qMax(s.width() + h / 2, h + h / 2));
        }
        return s;
    }
};
