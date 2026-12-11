// SPDX-License-Identifier: GPL-2.0-or-later
// KRIMBLE 2026-12-07: the 3D color triangle (the d4, tetrahedron, color picker) as a plain widget; the panel is krimble_color_tetra_dock.h.
// His words (Dec 6): "then 3d color triangle." Back burner spec (Nov 21): "d4 (tetrahedron) color picker with 3D rotation:
// four corners hue, white, black and a chosen fourth color (mid-gray by default)."
#pragma once

#include <QConicalGradient>
#include <QGestureEvent>
#include <QImage>
#include <QPinchGesture>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QQuaternion>
#include <QVector3D>
#include <QWidget>
#include <QtMath>
#include <array>
#include <functional>

class KrimbleColorTetra : public QWidget
{
public:
    explicit KrimbleColorTetra(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumSize(120, 120);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        m_corner = {QColor::fromHsvF(0.0, 1.0, 1.0), QColor(Qt::white), QColor(Qt::black), QColor(128, 128, 128)};
        // a first view that shows three faces, with the hue corner near the top
        m_rotation = QQuaternion::fromEulerAngles(-25.0f, 35.0f, 0.0f);
        // 2026-12-07 3:38 PM MST (1.0.91 list 3: "put on a black background with a color wheel circle behind it. Add pinch zoom. Add clockwise and counter clockwise rotation when touching outside object. Remove lines. Put color points outside the triangle. Add effect like a glass triangle when rotating object."): two fingers zoom
        grabGesture(Qt::PinchGesture);
        setAttribute(Qt::WA_AcceptTouchEvents);
    }

    std::function<void(qreal)> onHue;   // 2026-12-07 3:38 PM MST (1.0.91 list 3): a touch on the color wheel ring sets the hue

    std::function<void(const QColor &)> onPick;

    void setHue(qreal hue01)
    {
        m_corner[0] = QColor::fromHsvF(qBound<qreal>(0.0, hue01, 1.0), 1.0, 1.0);
        m_hue = qBound<qreal>(0.0, hue01, 1.0);   // 2026-12-07 3:38 PM MST (1.0.91 list 3): the mark on the color wheel ring
        cornersChanged();
    }
    void setFourth(const QColor &c)
    {
        if (!c.isValid()) return;
        m_corner[3] = c;
        cornersChanged();
    }
    void setRotateOnly(bool on) { m_rotateOnly = on; }

    QSize sizeHint() const override { return QSize(240, 220); }

protected:
    void resizeEvent(QResizeEvent *) override { m_dirty = true; }

    void paintEvent(QPaintEvent *) override
    {
        if (m_dirty) render();
        QPainter p(this);
        // p.drawImage(rect(), m_image);
        // p.setRenderHint(QPainter::Antialiasing);
        // 2026-12-07 3:38 PM MST (1.0.91 list 3: "put on a black background with a color wheel circle behind it. Add pinch zoom. Add clockwise and counter clockwise rotation when touching outside object. Remove lines. Put color points outside the triangle. Add effect like a glass triangle when rotating object."): black background, a color wheel ring behind the solid
        p.fillRect(rect(), Qt::black);
        p.setRenderHint(QPainter::Antialiasing);
        {
            const QPointF c = centre();
            QConicalGradient wheel(c, 90.0);
            for (int i = 0; i <= 12; ++i) wheel.setColorAt(i / 12.0, QColor::fromHsvF(qMin(1.0, i / 12.0) >= 1.0 ? 0.0 : i / 12.0, 1.0, 1.0));
            QPainterPath ring;
            ring.addEllipse(c, ringOuter(), ringOuter());
            ring.addEllipse(c, ringInner(), ringInner());
            p.fillPath(ring, wheel);
            // the hue mark on the ring
            const qreal a = qDegreesToRadians(90.0 + m_hue * 360.0);
            const qreal mid = (ringInner() + ringOuter()) / 2.0;
            const QPointF m(c.x() + mid * qCos(a), c.y() - mid * qSin(a));
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(Qt::white, 2.0));
            p.drawEllipse(m, (ringOuter() - ringInner()) / 2.0 + 1.0, (ringOuter() - ringInner()) / 2.0 + 1.0);
        }
        if (m_turning && m_pressed) p.setOpacity(0.78);   // glass: the solid is see-through while it turns
        p.drawImage(rect(), m_image);
        p.setOpacity(1.0);
        if (m_turning && m_pressed) {
            // glass: a soft light across the faces that face you, brightest at the top left
            QPainterPath solid;
            for (const Face &f : faces()) {
                if (!facesYou(f)) continue;
                QPolygonF tri;
                tri << toScreen(rotated(f.a)) << toScreen(rotated(f.b)) << toScreen(rotated(f.c));
                solid.addPolygon(tri);
                solid.closeSubpath();
            }
            solid.setFillRule(Qt::WindingFill);
            const QRectF box = solid.boundingRect();
            QLinearGradient sheen(box.topLeft(), box.bottomRight());
            sheen.setColorAt(0.0, QColor(255, 255, 255, 150));
            sheen.setColorAt(0.35, QColor(255, 255, 255, 40));
            sheen.setColorAt(0.5, QColor(255, 255, 255, 0));
            sheen.setColorAt(0.8, QColor(255, 255, 255, 30));
            sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
            p.fillPath(solid, sheen);
        }

        // edges of the faces that face you, and a small dot at each corner
        const QColor ink = palette().color(QPalette::WindowText);
        p.setPen(QPen(ink, 1.0));
        std::array<QPointF, 4> s;
        for (int i = 0; i < 4; ++i) s[i] = toScreen(rotated(i));
        // for (const Face &f : faces()) {
        //     if (!facesYou(f)) continue;
        //     p.drawLine(s[f.a], s[f.b]); p.drawLine(s[f.b], s[f.c]); p.drawLine(s[f.c], s[f.a]);
        // }
        // 2026-12-07 3:38 PM MST (1.0.91 list 3: "put on a black background with a color wheel circle behind it. Add pinch zoom. Add clockwise and counter clockwise rotation when touching outside object. Remove lines. Put color points outside the triangle. Add effect like a glass triangle when rotating object."): no lines; each corner's color point sits outside the solid, out from its corner
        Q_UNUSED(ink);
        p.setPen(QPen(QColor(128, 128, 128), 1.0));
        for (int i = 0; i < 4; ++i) s[i] = centre() + (s[i] - centre()) * 1.0 + unitFromCentre(s[i]) * 12.0;
        for (int i = 0; i < 4; ++i) {
            bool seen = false;   // a corner is seen when a face that faces you has it
            for (const Face &f : faces()) if (facesYou(f) && (f.a == i || f.b == i || f.c == i)) { seen = true; break; }
            if (!seen) continue;
            p.setBrush(m_corner[i]);
            // p.drawEllipse(s[i], 4.0, 4.0);
            p.drawEllipse(s[i], 5.0, 5.0);   // 2026-12-07 3:38 PM MST (1.0.91 list 3): a little larger, outside the solid
        }

        // the picked spot: a ring, when it is on a face that faces you
        if (m_hasPick) {
            QVector3D pos;
            for (int i = 0; i < 4; ++i) pos += rotated(i) * float(m_weight[i]);
            bool shown = false;
            for (const Face &f : faces()) {
                if (!facesYou(f)) continue;
                const int other = 6 - f.a - f.b - f.c;
                if (m_weight[other] < 1e-6) { shown = true; break; }
            }
            if (shown) {
                const QPointF c = toScreen(pos);
                const QColor picked = blend(m_weight);
                const QColor ring = qGray(picked.rgb()) > 128 ? QColor(Qt::black) : QColor(Qt::white);
                p.setBrush(Qt::NoBrush);
                p.setPen(QPen(ring, 2.0));
                p.drawEllipse(c, 7.0, 7.0);
            }
        }
    }

    void mousePressEvent(QMouseEvent *e) override
    {
        m_last = e->pos();
        m_pressed = true;
        // m_turning = m_rotateOnly || !pickAt(e->pos());
        // 2026-12-07 3:38 PM MST (1.0.91 list 3: "put on a black background with a color wheel circle behind it. Add pinch zoom. Add clockwise and counter clockwise rotation when touching outside object. Remove lines. Put color points outside the triangle. Add effect like a glass triangle when rotating object."): a touch on the ring sets the hue; a touch anywhere else outside the solid
        // turns it clockwise or counterclockwise (round the centre, as the finger goes round); Rotate still turns it every way
        m_onRing = false;
        m_spinning = false;
        if (m_rotateOnly) {
            m_turning = true;
        } else if (pickAt(e->pos())) {
            m_turning = false;
        } else if (hueAt(e->pos())) {
            m_turning = false;
            m_onRing = true;
        } else {
            m_turning = true;
            m_spinning = true;
        }
        update();
        e->accept();
    }

    void mouseMoveEvent(QMouseEvent *e) override
    {
        if (!m_pressed) return;
        if (m_onRing) { hueAt(e->pos(), true); e->accept(); return; }
        if (m_turning && m_spinning) {
            // 2026-12-07 3:38 PM MST (1.0.91 list 3): round the centre, the way the finger goes
            const QPointF c = centre();
            const qreal a0 = qAtan2(m_last.y() - c.y(), m_last.x() - c.x());
            const qreal a1 = qAtan2(e->pos().y() - c.y(), e->pos().x() - c.x());
            qreal da = qRadiansToDegrees(a1 - a0);
            while (da > 180.0) da -= 360.0;
            while (da < -180.0) da += 360.0;
            m_last = e->pos();
            // screen y runs down, so a turn that looks clockwise is a negative turn round the axis toward you
            m_rotation = QQuaternion::fromAxisAndAngle(QVector3D(0.0f, 0.0f, 1.0f), float(-da)) * m_rotation;
            m_rotation.normalize();
            m_dirty = true;
            update();
        } else if (m_turning) {
            const QPointF d = e->pos() - m_last;
            m_last = e->pos();
            const float angle = float(qSqrt(d.x() * d.x() + d.y() * d.y()) * 180.0 / qMax(60.0, radius() * M_PI));
            if (angle <= 0.0f) return;
            // screen y runs down, so a drag down turns the near side down
            const QVector3D axis(float(d.y()), float(d.x()), 0.0f);
            m_rotation = QQuaternion::fromAxisAndAngle(axis.normalized(), angle) * m_rotation;
            m_rotation.normalize();
            m_dirty = true;
            update();
        } else {
            pickAt(e->pos());
        }
        e->accept();
    }

    void mouseReleaseEvent(QMouseEvent *e) override
    {
        m_pressed = false;
        m_onRing = false;
        update();   // 2026-12-07 3:38 PM MST (1.0.91 list 3): the glass look ends when the finger lifts
        e->accept();
    }

    // 2026-12-07 3:38 PM MST (1.0.91 list 3: "put on a black background with a color wheel circle behind it. Add pinch zoom. Add clockwise and counter clockwise rotation when touching outside object. Remove lines. Put color points outside the triangle. Add effect like a glass triangle when rotating object."): two fingers pinch to zoom (a mouse wheel too)
    bool event(QEvent *e) override
    {
        if (e->type() == QEvent::Gesture) {
            if (auto *pinch = static_cast<QPinchGesture *>(static_cast<QGestureEvent *>(e)->gesture(Qt::PinchGesture))) {
                if (pinch->changeFlags() & QPinchGesture::ScaleFactorChanged) {
                    m_zoom = qBound<qreal>(0.5, m_zoom * pinch->scaleFactor(), 3.0);
                    m_pressed = false;   // a pinch is not a pick or a turn
                    m_dirty = true;
                    update();
                }
                e->accept();
                return true;
            }
        }
        return QWidget::event(e);
    }

    void wheelEvent(QWheelEvent *e) override
    {
        m_zoom = qBound<qreal>(0.5, m_zoom * (e->angleDelta().y() > 0 ? 1.1 : 1.0 / 1.1), 3.0);
        m_dirty = true;
        update();
        e->accept();
    }

private:
    struct Face { int a, b, c; };

    // 2026-12-07 3:38 PM MST (1.0.91 list 3): the ring and the centre
    QPointF centre() const { return QPointF(width() / 2.0, height() / 2.0); }
    qreal ringOuter() const { return 0.48 * qMin(width(), height()); }
    qreal ringInner() const { return 0.41 * qMin(width(), height()); }
    QPointF unitFromCentre(const QPointF &pt) const
    {
        const QPointF d = pt - centre();
        const qreal len = qSqrt(d.x() * d.x() + d.y() * d.y());
        return len > 1e-6 ? d / len : QPointF(0, -1);
    }
    bool hueAt(const QPointF &pt, bool anywhere = false)
    {
        const QPointF d = pt - centre();
        const qreal len = qSqrt(d.x() * d.x() + d.y() * d.y());
        if (!anywhere && (len < ringInner() - 4.0 || len > ringOuter() + 4.0)) return false;
        qreal deg = qRadiansToDegrees(qAtan2(-d.y(), d.x())) - 90.0;
        while (deg < 0.0) deg += 360.0;
        while (deg >= 360.0) deg -= 360.0;
        setHue(deg / 360.0);
        if (onHue) onHue(deg / 360.0);
        return true;
    }

    static const std::array<Face, 4> &faces()
    {
        static const std::array<Face, 4> f = {{{0, 1, 2}, {0, 1, 3}, {0, 2, 3}, {1, 2, 3}}};
        return f;
    }

    static QVector3D corner3D(int i)
    {
        // a regular tetrahedron around the centre: hue, white, black, fourth
        static const QVector3D v[4] = {QVector3D(0.0f, 1.0f, 0.0f),
                                       QVector3D(-0.9428f, -0.3333f, 0.0f),
                                       QVector3D(0.4714f, -0.3333f, 0.8165f),
                                       QVector3D(0.4714f, -0.3333f, -0.8165f)};
        return v[i];
    }

    QVector3D rotated(int i) const { return m_rotation.rotatedVector(corner3D(i)); }

    // qreal radius() const { return 0.46 * qMin(width(), height()); }
    // 2026-12-07 3:38 PM MST (1.0.91 list 3): smaller, inside the color wheel ring, with room for the color points; two fingers zoom it
    qreal radius() const { return 0.30 * qMin(width(), height()) * m_zoom; }

    QPointF toScreen(const QVector3D &v) const
    {
        // return QPointF(width() / 2.0 + radius() * v.x(), height() / 2.0 + radius() * 0.08 - radius() * v.y());
        return QPointF(width() / 2.0 + radius() * v.x(), height() / 2.0 - radius() * v.y());   // 2026-12-07 3:38 PM MST: centred in the ring
    }

    bool facesYou(const Face &f) const
    {
        const QVector3D a = rotated(f.a), b = rotated(f.b), c = rotated(f.c);
        QVector3D n = QVector3D::crossProduct(b - a, c - a);
        const QVector3D centre = (a + b + c) / 3.0f;
        if (QVector3D::dotProduct(n, centre) < 0.0f) n = -n;   // the outward side (the solid's centre is the origin)
        return n.z() > 1e-4f;
    }

    // the weights of a screen point on a face (as seen); false when outside it
    bool faceWeights(const Face &f, const QPointF &pt, qreal &wa, qreal &wb, qreal &wc) const
    {
        return weightsIn(toScreen(rotated(f.a)), toScreen(rotated(f.b)), toScreen(rotated(f.c)), pt, wa, wb, wc);
    }

    static bool weightsIn(const QPointF &a, const QPointF &b, const QPointF &c, const QPointF &pt, qreal &wa, qreal &wb, qreal &wc)
    {
        const qreal det = (b.y() - c.y()) * (a.x() - c.x()) + (c.x() - b.x()) * (a.y() - c.y());
        if (qAbs(det) < 1e-9) return false;
        wa = ((b.y() - c.y()) * (pt.x() - c.x()) + (c.x() - b.x()) * (pt.y() - c.y())) / det;
        wb = ((c.y() - a.y()) * (pt.x() - c.x()) + (a.x() - c.x()) * (pt.y() - c.y())) / det;
        wc = 1.0 - wa - wb;
        const qreal e = -1e-6;
        return wa >= e && wb >= e && wc >= e;
    }

    QColor blend(const std::array<qreal, 4> &w) const
    {
        qreal r = 0, g = 0, b = 0;
        for (int i = 0; i < 4; ++i) {
            r += w[i] * m_corner[i].redF();
            g += w[i] * m_corner[i].greenF();
            b += w[i] * m_corner[i].blueF();
        }
        return QColor::fromRgbF(qBound<qreal>(0, r, 1), qBound<qreal>(0, g, 1), qBound<qreal>(0, b, 1));
    }

    bool pickAt(const QPointF &pt)
    {
        for (const Face &f : faces()) {
            if (!facesYou(f)) continue;
            qreal wa, wb, wc;
            if (!faceWeights(f, pt, wa, wb, wc)) continue;
            m_weight = {0, 0, 0, 0};
            m_weight[f.a] = qMax<qreal>(0, wa);
            m_weight[f.b] = qMax<qreal>(0, wb);
            m_weight[f.c] = qMax<qreal>(0, wc);
            const qreal sum = m_weight[f.a] + m_weight[f.b] + m_weight[f.c];
            if (sum > 0) for (qreal &w : m_weight) w /= sum;
            m_hasPick = true;
            if (onPick) onPick(blend(m_weight));
            update();
            return true;
        }
        return false;
    }

    void cornersChanged()
    {
        m_dirty = true;
        if (m_hasPick && onPick) onPick(blend(m_weight));
        update();
    }

    void render()
    {
        const qreal dpr = devicePixelRatioF();
        m_image = QImage(QSize(qMax(1, int(width() * dpr)), qMax(1, int(height() * dpr))), QImage::Format_ARGB32_Premultiplied);
        m_image.setDevicePixelRatio(dpr);
        m_image.fill(Qt::transparent);
        // the faces that face you, with their corners on screen and their corner colors, worked out once
        struct Front { QPointF a, b, c; qreal ca[3], cb[3], cc[3]; QRectF box; };
        std::array<Front, 4> front;
        int count = 0;
        for (const Face &f : faces()) {
            if (!facesYou(f)) continue;
            Front &fr = front[count++];
            fr.a = toScreen(rotated(f.a)); fr.b = toScreen(rotated(f.b)); fr.c = toScreen(rotated(f.c));
            const QColor *cols[3] = {&m_corner[f.a], &m_corner[f.b], &m_corner[f.c]};
            qreal *dst[3] = {fr.ca, fr.cb, fr.cc};
            for (int k = 0; k < 3; ++k) { dst[k][0] = cols[k]->redF(); dst[k][1] = cols[k]->greenF(); dst[k][2] = cols[k]->blueF(); }
            const qreal left = qMin(fr.a.x(), qMin(fr.b.x(), fr.c.x())), right = qMax(fr.a.x(), qMax(fr.b.x(), fr.c.x()));
            const qreal top = qMin(fr.a.y(), qMin(fr.b.y(), fr.c.y())), bottom = qMax(fr.a.y(), qMax(fr.b.y(), fr.c.y()));
            fr.box = QRectF(QPointF(left - 1, top - 1), QPointF(right + 1, bottom + 1));
        }
        for (int y = 0; y < m_image.height(); ++y) {
            QRgb *line = reinterpret_cast<QRgb *>(m_image.scanLine(y));
            const qreal py = (y + 0.5) / dpr;
            for (int x = 0; x < m_image.width(); ++x) {
                const QPointF pt((x + 0.5) / dpr, py);
                for (int k = 0; k < count; ++k) {
                    const Front &fr = front[k];
                    if (!fr.box.contains(pt)) continue;
                    qreal wa, wb, wc;
                    if (!weightsIn(fr.a, fr.b, fr.c, pt, wa, wb, wc)) continue;
                    const int r = qBound(0, qRound(255.0 * (wa * fr.ca[0] + wb * fr.cb[0] + wc * fr.cc[0])), 255);
                    const int g = qBound(0, qRound(255.0 * (wa * fr.ca[1] + wb * fr.cb[1] + wc * fr.cc[1])), 255);
                    const int b = qBound(0, qRound(255.0 * (wa * fr.ca[2] + wb * fr.cb[2] + wc * fr.cc[2])), 255);
                    line[x] = qRgb(r, g, b);
                    break;
                }
            }
        }
        m_dirty = false;
    }

    std::array<QColor, 4> m_corner;
    std::array<qreal, 4> m_weight {{0, 0, 0, 0}};
    bool m_hasPick {false};
    QQuaternion m_rotation;
    QImage m_image;
    bool m_dirty {true};
    bool m_turning {false};
    bool m_pressed {false};
    bool m_rotateOnly {false};
    bool m_onRing {false};     // 2026-12-07 3:38 PM MST (1.0.91 list 3)
    bool m_spinning {false};   // 2026-12-07 3:38 PM MST (1.0.91 list 3)
    qreal m_zoom {1.0};        // 2026-12-07 3:38 PM MST (1.0.91 list 3)
    qreal m_hue {0.0};         // 2026-12-07 3:38 PM MST (1.0.91 list 3)
    QPointF m_last;
};
