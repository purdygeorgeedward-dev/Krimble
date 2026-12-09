// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QColor>
#include <QImage>
#include <QLineF>
#include <QMouseEvent>
#include <QPainter>
#include <QTouchEvent>
#include <QVector>
#include <QWidget>
#include <QtMath>

#include <functional>

class KrimbleMixerPad : public QWidget
{
public:
    enum class Mode { Paint, Blend, Sample, Move };

    explicit KrimbleMixerPad(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_AcceptTouchEvents);
        setAttribute(Qt::WA_OpaquePaintEvent);
        setMinimumSize(100, 120);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setMode(Mode::Paint);
    }

    void setMode(Mode mode)
    {
        m_dragging = false;
        m_mode = mode;
        setCursor(mode == Mode::Move ? Qt::OpenHandCursor : Qt::CrossCursor);
    }

    QColor color() const { return m_color; }
    void setColor(const QColor &color) { if (color.isValid()) m_color = color; }
    void setBrushSize(int size) { m_brushSize = size; }
    void setOpacity(int opacity) { m_opacity = opacity / 100.0; }

    void clearPad()
    {
        if (m_surface.isNull()) return;
        finish();
        recordEdit();
        m_surface = QImage();
        update();
    }

    void undo() { restore(m_undo, m_redo); }
    void redo() { restore(m_redo, m_undo); }

    std::function<void(const QColor &)> onSample;
    std::function<void(bool, bool)> onHistoryChanged;

protected:
    void paintEvent(QPaintEvent *event) override
    {
        QPainter painter(this);
        painter.fillRect(event->rect(), Qt::white);
        painter.drawImage(-m_viewOrigin.toPoint(), m_surface);
    }

    void resizeEvent(QResizeEvent *event) override
    {
        m_surfaceSize = m_surfaceSize.expandedTo(event->size());
        setViewOrigin(m_viewOrigin);
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && m_touchId == -1) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            begin(event->position());
#else
            begin(event->localPos());
#endif
        }
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (m_touchId == -1 && (event->buttons() & Qt::LeftButton)) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            advance(event->position());
#else
            advance(event->localPos());
#endif
        }
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && m_touchId == -1) finish();
    }

    bool event(QEvent *event) override
    {
        switch (event->type()) {
        case QEvent::TouchBegin:
        case QEvent::TouchUpdate:
        case QEvent::TouchEnd: {
            auto *touch = static_cast<QTouchEvent *>(event);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            const auto &points = touch->points();
#else
            const auto &points = touch->touchPoints();
#endif
            for (const auto &point : points) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                const QPointF pos = point.position();
                const bool released = point.state() == QEventPoint::Released;
#else
                const QPointF pos = point.pos();
                const bool released = point.state() == Qt::TouchPointReleased;
#endif
                if (event->type() == QEvent::TouchBegin && !released) {
                    m_touchId = point.id();
                    begin(pos);
                    break;
                }
                if (point.id() != m_touchId) continue;
                advance(pos);
                if (released) finishTouch();
                break;
            }
            if (event->type() == QEvent::TouchEnd) finishTouch();
            event->accept();
            return true;
        }
        case QEvent::TouchCancel:
            finishTouch();
            event->accept();
            return true;
        default:
            return QWidget::event(event);
        }
    }

private:
    void finishTouch()
    {
        m_touchId = -1;
        finish();
    }

    void finish()
    {
        m_dragging = false;
        if (m_mode == Mode::Move) setCursor(Qt::OpenHandCursor);
    }

    void begin(const QPointF &pos)
    {
        m_lastPoint = pos;
        m_dragging = true;
        m_strokeRecorded = false;
        m_distanceToDab = dabSpacing();

        switch (m_mode) {
        case Mode::Paint:
            m_strokeColor = m_color;
            dab(pos + m_viewOrigin.toPoint());
            update();
            break;
        case Mode::Blend:
            m_strokeColor = QColor();
            pickUp(pos + m_viewOrigin.toPoint());
            break;
        case Mode::Sample:
            sample(pos);
            break;
        case Mode::Move:
            setCursor(Qt::ClosedHandCursor);
            break;
        }
    }

    void advance(const QPointF &pos)
    {
        if (!m_dragging || m_lastPoint == pos) return;
        switch (m_mode) {
        case Mode::Move:
            setViewOrigin(m_viewOrigin + m_lastPoint - pos);
            update();
            break;
        case Mode::Sample:
            sample(pos);
            break;
        case Mode::Paint:
        case Mode::Blend:
            drawAlong(QLineF(m_lastPoint, pos));
            update();
            break;
        }
        m_lastPoint = pos;
    }

    void setViewOrigin(const QPointF &pos)
    {
        m_viewOrigin = QPointF(qBound<qreal>(0, pos.x(), m_surfaceSize.width() - width()),
                              qBound<qreal>(0, pos.y(), m_surfaceSize.height() - height()));
    }

    void drawAlong(const QLineF &line)
    {
        const qreal distance = line.length();
        const QPoint origin = m_viewOrigin.toPoint();
        while (m_distanceToDab <= distance) {
            dab(line.pointAt(m_distanceToDab / distance) + origin);
            m_distanceToDab += dabSpacing();
        }
        m_distanceToDab -= distance;
    }

    qreal dabSpacing() const { return qMax<qreal>(1, m_brushSize * 0.18); }

    QColor pigmentAt(const QPointF &pos) const
    {
        const QPoint pixel(qFloor(pos.x()), qFloor(pos.y()));
        return m_surface.rect().contains(pixel) ? m_surface.pixelColor(pixel) : QColor(Qt::transparent);
    }

    void sample(const QPointF &pos)
    {
        if (!onSample || !QRectF(rect()).contains(pos)) return;
        const QColor pigment = pigmentAt(pos + m_viewOrigin.toPoint());
        const qreal alpha = pigment.alphaF();
        onSample(QColor::fromRgbF(1 - alpha * (1 - pigment.redF()),
                                 1 - alpha * (1 - pigment.greenF()),
                                 1 - alpha * (1 - pigment.blueF())));
    }

    void pickUp(const QPointF &pos)
    {
        const QColor pigment = pigmentAt(pos);
        if (pigment.alpha() == 0) return;
        if (!m_strokeColor.isValid()) {
            m_strokeColor = QColor(pigment.red(), pigment.green(), pigment.blue());
            return;
        }
        const qreal pickup = 0.25 * pigment.alphaF();
        m_strokeColor = QColor::fromRgbF(m_strokeColor.redF() + (pigment.redF() - m_strokeColor.redF()) * pickup,
                                       m_strokeColor.greenF() + (pigment.greenF() - m_strokeColor.greenF()) * pickup,
                                       m_strokeColor.blueF() + (pigment.blueF() - m_strokeColor.blueF()) * pickup);
    }

    void dab(const QPointF &pos)
    {
        const qreal radius = m_brushSize / 2.0;
        if (!QRectF(QPointF(), m_surfaceSize).adjusted(-radius, -radius, radius, radius).contains(pos)) return;
        if (m_mode == Mode::Blend) pickUp(pos);
        if (!m_strokeColor.isValid()) return;
        if (!m_strokeRecorded) {
            recordEdit();
            m_strokeRecorded = true;
        }
        if (m_surface.size() != m_surfaceSize) {
            QImage enlarged(m_surfaceSize, QImage::Format_ARGB32_Premultiplied);
            enlarged.fill(Qt::transparent);
            {
                QPainter painter(&enlarged);
                painter.drawImage(QPoint(), m_surface);
            }
            m_surface = enlarged;
        }

        QPainter painter(&m_surface);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        QColor ink = m_strokeColor;
        ink.setAlphaF(ink.alphaF() * m_opacity);
        if (m_mode == Mode::Blend) {
            ink.setAlphaF(0.35 * ink.alphaF());
            QRadialGradient brush(pos, radius);
            brush.setColorAt(0, ink);
            ink.setAlpha(0);
            brush.setColorAt(1, ink);
            painter.setBrush(brush);
        } else {
            painter.setBrush(ink);
        }
        painter.drawEllipse(pos, radius, radius);
    }

    void recordEdit()
    {
        m_redo.clear();
        m_undo.append(m_surface);
        // Image copies share storage until the first dab. Keep full-size snapshots bounded on large displays.
        const qint64 imageBytes = qint64(m_surfaceSize.width()) * m_surfaceSize.height() * 4;
        const int limit = int(qBound<qint64>(1, (32 * 1024 * 1024) / imageBytes, 12));
        if (m_undo.size() > limit) m_undo.remove(0, m_undo.size() - limit);
        historyChanged();
    }

    void restore(QVector<QImage> &from, QVector<QImage> &to)
    {
        if (from.isEmpty()) return;
        finish();
        to.append(m_surface);
        m_surface = from.takeLast();
        historyChanged();
        update();
    }

    void historyChanged()
    {
        if (onHistoryChanged) onHistoryChanged(!m_undo.isEmpty(), !m_redo.isEmpty());
    }

    Mode m_mode = Mode::Paint;
    QColor m_color = Qt::black;
    QColor m_strokeColor;
    QSize m_surfaceSize {640, 480};
    QImage m_surface;
    QVector<QImage> m_undo;
    QVector<QImage> m_redo;
    QPointF m_viewOrigin;
    QPointF m_lastPoint;
    int m_touchId = -1;
    int m_brushSize = 24;
    qreal m_opacity = 1;
    qreal m_distanceToDab = 0;
    bool m_dragging = false;
    bool m_strokeRecorded = false;
};
