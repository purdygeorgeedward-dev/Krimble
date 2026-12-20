/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <QApplication>
#include <QKeyEvent>
#include <QLineF>
#include <QPainter>
#include <QTouchEvent>
#include <QTransform>
#include <QWidget>
#include <functional>
#include <utility>
#include <klocalizedstring.h>

// Owns input until both fingers leave, so no part of this pinch can zoom the canvas.
class KrimbleBrushResizeOverlay final : public QWidget
{
public:
    KrimbleBrushResizeOverlay(QWidget *canvas, qreal size, qreal maximum, qreal scale,
                             std::function<bool()> valid, std::function<void(qreal)> resizeBrush)
        : QWidget(canvas->window())
        , m_size(size)
        , m_maximum(qMax<qreal>(0.01, maximum))
        , m_scale(scale)
        , m_valid(std::move(valid))
        , m_resizeBrush(std::move(resizeBrush))
    {
        setObjectName(QStringLiteral("krimbleBrushResizeOverlay"));
        setAccessibleName(i18n("Pinch to Resize Brush"));
        setAttribute(Qt::WA_AcceptTouchEvents);
        setFocusPolicy(Qt::StrongFocus);
        setGeometry(parentWidget()->rect());
        m_center = mapFromGlobal(canvas->mapToGlobal(canvas->rect().center()));
        parentWidget()->installEventFilter(this);
        connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
            if (state != Qt::ApplicationActive) finish();
        });
    }

protected:
    bool event(QEvent *event) override
    {
        switch (event->type()) {
        case QEvent::TouchBegin:
        case QEvent::TouchUpdate: {
            event->accept();
            const auto points = static_cast<QTouchEvent *>(event)->touchPoints();
            if (!m_valid() || points.size() != 2
                || (static_cast<QTouchEvent *>(event)->touchPointStates() & Qt::TouchPointReleased)) return true;

            const qreal distance = QLineF(points[0].pos(), points[1].pos()).length();
            if (distance < 10.0) return true;
            m_center = (points[0].pos() + points[1].pos()) / 2.0;
            if (m_startDistance <= 0.0) {
                m_startDistance = distance;
                m_startSize = m_size;
            } else {
                m_size = qBound<qreal>(0.01, m_startSize * distance / m_startDistance, m_maximum);
                m_resizeBrush(m_size);
            }
            update();
            return true;
        }
        case QEvent::TouchEnd:
        case QEvent::TouchCancel:
        case QEvent::MouseButtonRelease:
            event->accept();
            finish();
            return true;
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonDblClick:
        case QEvent::MouseMove:
        case QEvent::Wheel:
            event->accept();
            return true;
        case QEvent::KeyPress: {
            const int key = static_cast<QKeyEvent *>(event)->key();
            event->accept();
            if (key == Qt::Key_Escape || key == Qt::Key_Back) finish();
            return true;
        }
        default:
            return QWidget::event(event);
        }
    }

    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == parentWidget()) {
            if (event->type() == QEvent::Resize) {
                setGeometry(parentWidget()->rect());
            } else if (event->type() == QEvent::Hide) {
                finish();
            }
        }
        return false;
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.fillRect(rect(), QColor(0, 0, 0, 45));
        painter.setRenderHint(QPainter::Antialiasing);
        const qreal limit = qMax<qreal>(4.0, qMin(width(), height()) * 0.44);
        const qreal radius = qBound<qreal>(4.0, m_size * m_scale / 2.0, limit);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(Qt::black, 4));
        painter.drawEllipse(m_center, radius, radius);
        painter.setPen(QPen(Qt::white, 2));
        painter.drawEllipse(m_center, radius, radius);
    }

private:
    void finish()
    {
        hide();
        deleteLater();
    }

    qreal m_size;
    qreal m_maximum;
    qreal m_scale;
    qreal m_startDistance = 0.0;
    qreal m_startSize = 0.0;
    QPointF m_center;
    std::function<bool()> m_valid;
    std::function<void(qreal)> m_resizeBrush;
};
