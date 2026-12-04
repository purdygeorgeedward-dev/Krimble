/*
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <QProxyStyle>
#include <QPainter>
#include <QScrollBar>
#include <QStyleOption>
#include <QApplication>
#include <QPushButton>
#include <QToolButton>
#include <QDialog>
#include <QTabBar>
#include "KrimbleBWLook.h"   // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so."): Black and White

class KrimbleScrollBarStyle : public QProxyStyle
{
public:
    explicit KrimbleScrollBarStyle(QStyle *base) : QProxyStyle(base) {}

    // Krimble 2026-11-29 (George: "Fix it in .80 please." - "Aqua is everywhere. Let's go to the design we made yesterday.
    // Lines around buttons and solid blue selections."): buttons are drawn here, once, by the app style, the same code as
    // fork-1.0.71's KrimbleButtonStyle.h. This replaces the aqua painter watcher (KrimbleAquaButtonPainter, now unhooked in
    // KrimbleGlowAndDocking.inc). Unselected: a rounded outline, no fill, no bevel, no glow. Selected or pressed: flat #0b87dd,
    // the menu highlight blue. Everywhere except Color Lab, the toolbox, color swatches, tab bars and the menu bar.
    // Cyber keeps its own look ("Cyber is not like other themes").
    static bool krimbleButtonsOff() { return qApp->property("krimbleCyberTheme").toBool(); }

    // Krimble 2026-11-29 (Dark Modern, Light Modern, Charcoal, from fork-1.0.71): an outlined pill with no fill, a gray fill when
    // pressed or on; the default button a heavier line. Light Modern: dark lines on light.
    static bool krimbleModern() { return qApp->property("krimbleModernTheme").toBool(); }
    static void krimblePaintModern(QPainter *p, const QRectF &rect, bool down, bool isDefault)
    {
        const QRectF r = rect.adjusted(3.5, 3.5, -3.5, -3.5);
        if (r.width() < 6 || r.height() < 6) return;
        const qreal radius = r.height() / 2.0;
        const bool light = qApp->property("krimbleModernLightTheme").toBool();
        p->save();
        p->setRenderHint(QPainter::Antialiasing, true);
        p->setPen(QPen(isDefault ? (light ? QColor(40, 40, 40) : QColor(230, 230, 230)) : (light ? QColor(110, 110, 110) : QColor(160, 160, 160)), isDefault ? 2.0 : 1.2));
        p->setBrush(down ? (light ? QColor(205, 205, 205) : QColor(80, 80, 80)) : QColor(Qt::transparent));
        p->drawRoundedRect(r, radius, radius);
        p->restore();
    }

    // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so."): the Black and White theme's buttons, the
    // old Mac look: a thin black rounded box, black when pressed or on; the default button a heavy ring (same as .86 KrimbleButtonStyle.h)
    static bool krimbleBW() { return qApp->property("krimbleBWTheme").toBool(); }
    // 2026-12-04 (.85, from .86; George, Dec 1: "I'd also like to try the Brimstone theme concept again. The grey shaded buttons in toolbox would be ideal for that." Dec 4: "Go. Do it all.")
    static bool krimbleBrim() { return qApp->property("krimbleBrimstoneTheme").toBool(); }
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

    // push buttons anywhere, and tool buttons inside dialogs
    static bool krimbleHandles(const QWidget *w)
    {
        if (!w || krimbleButtonsOff()) return false;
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
            if (p->inherits("KisColorSelectorNgDock")) return false;   // Color Lab is protected
        }
        return true;
    }

    // tool buttons outside dialogs (panels). Icon-only flat ones show no outline until they are on or pressed.
    static bool krimbleHandlesPanelTool(const QWidget *w)
    {
        if (!w || krimbleButtonsOff() || !qobject_cast<const QToolButton *>(w)) return false;
        if (krimbleHandles(w)) return false;
        if (w->inherits("KoToolBoxButton") || w->inherits("KisColorButton") || w->inherits("KoColorPopupButton") || w->inherits("KoDualColorButton")) return false;
        for (const QWidget *p = w->parentWidget(); p; p = p->parentWidget()) {
            if (p->inherits("KisColorSelectorNgDock") || p->inherits("QTabBar") || p->inherits("QMenuBar") || p->inherits("KoToolBox")) return false;
        }
        return true;
    }

    // 2026-12-01 (.85, from .86 f9b16883; George Nov 30 10:55 MST: "I also don't want buttons that are a wide line around a tiny
    // icon." "No oval. Just the icon."): a button that shows only an icon (no text) gets no outline until pressed or on
    static bool krimbleIconOnly(const QStyleOption *o)
    {
        if (const QStyleOptionButton *b = qstyleoption_cast<const QStyleOptionButton *>(o)) return b->text.isEmpty() && !b->icon.isNull();
        if (const QStyleOptionToolButton *t = qstyleoption_cast<const QStyleOptionToolButton *>(o))
            return !t->icon.isNull() && (t->toolButtonStyle == Qt::ToolButtonIconOnly || t->text.isEmpty());
        return false;
    }

    // the button itself: rounded rectangle (corner up to 24 units, pill ends), outline 3 in the text color (alpha 200, 90 disabled),
    // or flat #0b87dd when selected or pressed
    static void krimblePaintButton(QPainter *p, const QRectF &rect, bool selected, bool enabled, qreal dpr)
    {
        const qreal real = 1.0 / qMax<qreal>(1.0, dpr);
        const QRectF r = rect.adjusted(4.0 * real, 4.0 * real, -4.0 * real, -4.0 * real);
        if (r.width() < 2 || r.height() < 2) return;
        // const qreal radius = qMin<qreal>(10.0, qMin(r.width(), r.height()) / 4.0);
        // Krimble 2026-11-29 10:47 (George, after demos radius16/radius24/line3: "Yes. Perfect."): corner up to 24, which gives
        // full pill ends at normal button height
        const qreal radius = qMin<qreal>(24.0, qMin(r.width(), r.height()) / 2.0);
        p->save();
        p->setRenderHint(QPainter::Antialiasing, true);
        if (selected) {
            p->setPen(Qt::NoPen);
            p->setBrush(QColor(0x0b, 0x87, 0xdd));
            p->drawRoundedRect(r, radius, radius);
        } else {
            QColor outline = qApp->palette().color(QPalette::ButtonText);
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

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override
    {
        // 2026-12-01 (.85, from .86; George: "No oval. Just the icon."): an icon-only button draws no outline until it is pressed or on
        if ((element == PE_PanelButtonCommand || element == PE_PanelButtonTool || element == PE_PanelButtonBevel || element == PE_FrameButtonTool)
                && krimbleHandles(widget) && krimbleIconOnly(option) && !(option->state & (State_Sunken | State_On))) {
            return;
        }
        if ((element == PE_PanelButtonCommand || element == PE_PanelButtonTool || element == PE_PanelButtonBevel || element == PE_FrameButtonTool)
                && krimbleHandles(widget)) {
            if (element == PE_FrameButtonTool) return;
            if (krimbleBrim()) {   // 2026-12-04 (.85, from .86; George, Dec 1: "I'd also like to try the Brimstone theme concept again. The grey shaded buttons in toolbox would be ideal for that." Dec 4: "Go. Do it all.")
                const QStyleOptionButton *rb = qstyleoption_cast<const QStyleOptionButton *>(option);
                krimblePaintBrim(painter, QRectF(option->rect), option->state & (State_Sunken | State_On), rb && (rb->features & QStyleOptionButton::DefaultButton));
                return;
            }
            if (krimbleBW()) {   // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so.")
                const QStyleOptionButton *bb = qstyleoption_cast<const QStyleOptionButton *>(option);
                krimblePaintBW(painter, QRectF(option->rect), option->state & (State_Sunken | State_On),
                               bb && (bb->features & QStyleOptionButton::DefaultButton), widget ? widget->devicePixelRatioF() : 1.0);
                return;
            }
            if (krimbleModern()) {
                const QStyleOptionButton *mb = qstyleoption_cast<const QStyleOptionButton *>(option);
                krimblePaintModern(painter, QRectF(option->rect), option->state & (State_Sunken | State_On), mb && (mb->features & QStyleOptionButton::DefaultButton));
                return;
            }
            krimblePaintButton(painter, QRectF(option->rect), option->state & (State_Sunken | State_On), option->state & State_Enabled,
                               widget ? widget->devicePixelRatioF() : 1.0);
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

    // static int krimbleScrollExtent() { return 20; }
    // Krimble 2026-11-29 (build 84 list item 2, poo1: "Scroll bar is too thin"): 4 units wider, 24
    static int krimbleScrollExtent() { return 24; }

    int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr, const QWidget *widget = nullptr) const override
    {
        if (metric == PM_ScrollBarExtent) return krimbleScrollExtent();
        // Krimble 2026-11-29 (poo1: "X in image tab is too small, hard to hit with fingertip."): tab close button 26 units
        // (Qt's default is 16)
        if (metric == PM_TabCloseIndicatorWidth || metric == PM_TabCloseIndicatorHeight) return 26;
        return QProxyStyle::pixelMetric(metric, option, widget);
    }

    QRect subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl sc, const QWidget *widget = nullptr) const override
    {
        if (control == CC_ScrollBar) {
            if (const QStyleOptionSlider *s = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
                const bool vertical = s->orientation == Qt::Vertical;
                const QRect whole = s->rect;
                const int button = qMin(vertical ? whole.width() : whole.height(), (vertical ? whole.height() : whole.width()) / 3);
                const QRect subLine = vertical ? QRect(whole.left(), whole.top(), whole.width(), button) : QRect(whole.left(), whole.top(), button, whole.height());
                const QRect addLine = vertical ? QRect(whole.left(), whole.bottom() - button + 1, whole.width(), button) : QRect(whole.right() - button + 1, whole.top(), button, whole.height());
                const QRect r = vertical ? whole.adjusted(0, button, 0, -button) : whole.adjusted(button, 0, -button, 0);
                const int track = vertical ? r.height() : r.width();
                const int range = s->maximum - s->minimum;
                // const int len = range > 0 ? track / 2 : track;
                // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so."): in Black and White the scroll box is a small
                // square, as on the old Mac; other themes keep the handle at half the track
                const int len = range > 0 ? (krimbleBW() ? qMin(track, vertical ? whole.width() : whole.height()) : track / 2) : track;
                const int start = range > 0 ? sliderPositionFromValue(s->minimum, s->maximum, s->sliderPosition, track - len, s->upsideDown) : 0;
                const QRect slider = vertical ? QRect(r.left(), r.top() + start, r.width(), len) : QRect(r.left() + start, r.top(), len, r.height());
                switch (sc) {
                case SC_ScrollBarGroove: return r;
                case SC_ScrollBarSlider: return slider;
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
        // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so."): the Black and White scroll bar is the old Mac
        // one: a white bar with a black frame, a boxed hollow arrow at each end, the 50% dot-pattern gray in between, a small white
        // square box. All lines on whole screen pixels (KrimbleBWLook.h).
        if (control == CC_ScrollBar && krimbleBW()) {
            if (const QStyleOptionSlider *s = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
                const bool vertical = s->orientation == Qt::Vertical;
                const QRectF whole(s->rect);
                const QRectF sub(subControlRect(CC_ScrollBar, s, SC_ScrollBarSubLine, widget));
                const QRectF add(subControlRect(CC_ScrollBar, s, SC_ScrollBarAddLine, widget));
                const QRectF groove(subControlRect(CC_ScrollBar, s, SC_ScrollBarGroove, widget));
                const bool active = (s->state & State_Enabled) && s->maximum > s->minimum;
                KrimbleBW::paintFrame(*painter, whole, Qt::white);
                if (active) KrimbleBW::paintDither(*painter, groove);
                KrimbleBW::paintFrame(*painter, sub, (s->activeSubControls & SC_ScrollBarSubLine) && (s->state & State_Sunken) ? QColor(Qt::black) : QColor(Qt::white));
                KrimbleBW::paintFrame(*painter, add, (s->activeSubControls & SC_ScrollBarAddLine) && (s->state & State_Sunken) ? QColor(Qt::black) : QColor(Qt::white));
                KrimbleBW::paintScrollArrow(*painter, sub, vertical ? 0 : 2);
                KrimbleBW::paintScrollArrow(*painter, add, vertical ? 1 : 3);
                if (active) KrimbleBW::paintFrame(*painter, QRectF(subControlRect(CC_ScrollBar, s, SC_ScrollBarSlider, widget)), Qt::white);
                return;
            }
        }
        // 2026-12-04 (.85, from .86; George, Dec 1: "I'd also like to try the Brimstone theme concept again. The grey shaded buttons in toolbox would be ideal for that." Dec 4: "Go. Do it all.")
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
        // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so."): a striped white title bar, the title on a white
        // plate in the middle, a close box at the left
        if (control == CC_TitleBar && krimbleBW()) {
            if (const QStyleOptionTitleBar *t = qstyleoption_cast<const QStyleOptionTitleBar *>(option)) {
                const QRect r = t->rect;
                painter->save();
                painter->fillRect(r, Qt::white);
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
        if (control == CC_ScrollBar) {
            if (const QStyleOptionSlider *s = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
                const QColor window = s->palette.color(QPalette::Window);
                const QColor trackColor = window.darker(170);
                const QColor handleColor = window.lighter(135);
                const QColor light = handleColor.lighter(150);
                const QColor dark = handleColor.darker(230);
                painter->save();
                painter->fillRect(s->rect, trackColor);
                {
                    QStyleOptionSlider ends(*s);
                    ends.subControls = s->subControls & (SC_ScrollBarAddLine | SC_ScrollBarSubLine);
                    if (ends.subControls) QProxyStyle::drawComplexControl(CC_ScrollBar, &ends, painter, widget);
                }
                if (s->maximum > s->minimum) {
                    const QRectF h = QRectF(subControlRect(CC_ScrollBar, s, SC_ScrollBarSlider, widget)).adjusted(1, 1, -1, -1);
                    painter->fillRect(h, handleColor);
                    const QRectF b = h.adjusted(0.5, 0.5, -0.5, -0.5);
                    painter->setPen(QPen(light, 1));
                    painter->drawLine(b.topLeft(), b.topRight());
                    painter->drawLine(b.topLeft(), b.bottomLeft());
                    painter->setPen(QPen(dark, 1));
                    painter->drawLine(b.bottomLeft(), b.bottomRight());
                    painter->drawLine(b.topRight(), b.bottomRight());
                    const bool vertical = s->orientation == Qt::Vertical;
                    const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;
                    const int px = qMax(1, qRound(dpr));
                    const int stepPx = 3 * px;
                    const qreal lengthPx = (vertical ? h.height() : h.width()) * dpr;
                    const int ridges = qMax(2, int(lengthPx * 0.5 / stepPx));
                    const qreal acrossPx = qRound((vertical ? h.width() : h.height()) * 0.55 * dpr);
                    const qreal centreAlong = qRound(((vertical ? h.center().y() : h.center().x()) * dpr) - ridges * stepPx / 2.0);
                    const qreal centreAcross = qRound(((vertical ? h.center().x() : h.center().y()) * dpr) - acrossPx / 2.0);
                    painter->setRenderHint(QPainter::Antialiasing, false);
                    painter->save();
                    painter->scale(1.0 / dpr, 1.0 / dpr);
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
        // Krimble 2026-11-29: tool buttons, same look as above (see krimblePaintButton)
        if (control == CC_ToolButton && (krimbleHandles(widget) || krimbleHandlesPanelTool(widget))) {
            if (const QStyleOptionToolButton *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option)) {
                const bool selected = tb->state & (State_Sunken | State_On);
                const bool flat = (tb->state & State_AutoRaise) && !krimbleHandles(widget);
                // 2026-12-01 (.85, from .86; George Nov 30 11:45 MST: "Let me see what it looks like as a button with icon and name
                // together." "The buttons are good."; Dec 1: "The New menu is crowding the icons a little"): an icon-and-name tool button
                // keeps its icon inside the rounded outline; the label moves in from both ends by a quarter of the height
                QStyleOptionToolButton inner(*tb);
                if (tb->toolButtonStyle == Qt::ToolButtonTextBesideIcon && !tb->text.isEmpty()) {
                    const int inset = tb->rect.height() / 4;
                    inner.rect.adjust(inset, 0, -inset, 0);
                }
                // 2026-12-01 (.85, from .86; George: "No oval. Just the icon."): an icon-only tool button in a dialog is just its icon until pressed or on
                if (!selected && krimbleHandles(widget) && krimbleIconOnly(tb)) {
                    inner.state &= ~(State_Sunken | State_On | State_Raised | State_MouseOver | State_AutoRaise | State_HasFocus);
                    drawControl(CE_ToolButtonLabel, &inner, painter, widget);
                    return;
                }
                // if (selected || !flat) {
                if (selected || (!flat && !krimbleIconOnly(tb))) {
                    if (krimbleBrim()) krimblePaintBrim(painter, QRectF(tb->rect), selected, false);   // 2026-12-04 (.85, from .86): Brimstone
                    else if (krimbleBW()) krimblePaintBW(painter, QRectF(tb->rect), selected, false, widget ? widget->devicePixelRatioF() : 1.0);   // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so.")
                    else if (krimbleModern()) krimblePaintModern(painter, QRectF(tb->rect), selected, false);
                    else krimblePaintButton(painter, QRectF(tb->rect), selected, tb->state & State_Enabled, widget ? widget->devicePixelRatioF() : 1.0);
                }
                // QStyleOptionToolButton copy(*tb);
                QStyleOptionToolButton copy(inner);   // 2026-12-01: with the icon-and-name inset
                copy.state &= ~(State_Sunken | State_On | State_Raised | State_MouseOver | State_AutoRaise | State_HasFocus);
                if (selected && krimbleHandlesPanelTool(widget)) copy.palette.setColor(QPalette::ButtonText, Qt::white);
                if (selected && krimbleBW()) copy.palette.setColor(QPalette::ButtonText, Qt::white);   // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so."): white on black
                drawControl(CE_ToolButtonLabel, &copy, painter, widget);
                return;
            }
        }
        QProxyStyle::drawComplexControl(control, option, painter, widget);
    }
    // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so."): a pressed or switched-on push button is black in
    // Black and White, so its words are white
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
    // 2026-12-01 (.85, from .86; George: "The New menu is crowding the icons a little"): dialog buttons at least 36 high, with half
    // their height more width, the room the icon-and-name inset above uses
    QSize sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size, const QWidget *widget) const override
    {
        QSize s = QProxyStyle::sizeFromContents(type, option, size, widget);
        if ((type == CT_PushButton || type == CT_ToolButton) && krimbleHandles(widget)) {
            const int h = qMax(s.height(), 36);
            s.setHeight(h);
            s.setWidth(qMax(s.width() + h / 2, h + h / 2));
        }
        return s;
    }
};
