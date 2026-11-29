/*
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <QProxyStyle>
#include <QPainter>
#include <QScrollBar>
#include <QStyleOption>

class KrimbleScrollBarStyle : public QProxyStyle
{
public:
    explicit KrimbleScrollBarStyle(QStyle *base) : QProxyStyle(base) {}

    static int krimbleScrollExtent() { return 20; }

    int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr, const QWidget *widget = nullptr) const override
    {
        if (metric == PM_ScrollBarExtent) return krimbleScrollExtent();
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
                const int len = range > 0 ? track / 2 : track;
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
        QProxyStyle::drawComplexControl(control, option, painter, widget);
    }
};
