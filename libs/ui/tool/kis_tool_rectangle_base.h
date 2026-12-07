/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2009 Boudewijn Rempt <boud@valdyas.org>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef KIS_TOOL_RECTANGLE_BASE_H
#define KIS_TOOL_RECTANGLE_BASE_H

#include <kis_tool_shape.h>
#include <kis_cursor.h>
#include <QPainterPath>   // 2026-12-06: the Tail option (Krimble)

class KRITAUI_EXPORT KisToolRectangleBase : public KisToolShape
{
Q_OBJECT

Q_SIGNALS:
    void rectangleChanged(const QRectF &newRect);
    void sigRequestReloadConfig();

public Q_SLOTS:
    void constraintsChanged(bool forceRatio, bool forceWidth, bool forceHeight, float ratio, float width, float height);
    void roundCornersChanged(int rx, int ry);

    void requestStrokeEnd() override;
    void requestStrokeCancellation() override;

public:
    enum ToolType {
        PAINT,
        SELECT
    };

    explicit KisToolRectangleBase(KoCanvasBase * canvas, KisToolRectangleBase::ToolType type, const QCursor & cursor=KisCursor::load("tool_rectangle_cursor.png", 6, 6));

    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void beginPrimaryAction(KoPointerEvent *event) override;
    void continuePrimaryAction(KoPointerEvent *event) override;
    void endPrimaryAction(KoPointerEvent *event) override;

    void paint(QPainter& gc, const KoViewConverter &converter) override;
    void activate(const QSet<KoShape*> &shapes) override;
    void deactivate() override;

    QList<QPointer<QWidget> > createOptionWidgets() override;
    void showSize();

protected:
    virtual void finishRect(const QRectF &rect, qreal roundCornersX, qreal roundCornersY) = 0;

    QPointF m_dragCenter;
    QPointF m_dragStart;
    QPointF m_dragEnd;
    ToolType m_type;

    bool m_isRatioForced;
    bool m_isWidthForced;
    bool m_isHeightForced;
    bool m_rotateActive;
    float m_forcedRatio;
    float m_forcedWidth;
    float m_forcedHeight;
    int m_roundCornersX;
    int m_roundCornersY;
    qreal m_referenceAngle;
    qreal m_angle;
    qreal m_angleBuffer;
    Qt::KeyboardModifiers m_currentModifiers;

    bool isFixedSize();
    qreal getRotationAngle();
    QPainterPath drawX(const QPointF &pt);
    void applyConstraints(QSizeF& area, bool overrideRatio);
    void getRotatedPath(QPainterPath &path, const QPointF &center, const qreal &angle);

    void updateArea();
    virtual void paintRectangle(QPainter &gc, const QRectF &imageRect);
    virtual QRectF createRect(const QPointF &start, const QPointF &end);
    virtual bool showRoundCornersGUI() const;

    // 2026-12-06 10:17 PM MST (George: "Do shape extras, then multi point gradient tool, then virtual screens..."; Oct 30:
    // "Rounded Box is not a tool. It is a setting in the Rectangle tool's options. The Tail and the Speech Balloon are features
    // to add to a box or an oval; no separate tool and no separate toolbox icon"): the Tail option of the Rectangle and Ellipse
    // tools. With Tail on, a drawn box or oval waits; a tap on its outline sets where the tail starts and a drag (or a second tap)
    // sets the tip; the shape and the tail are painted as one joined outline. A tap away from the outline paints it with no tail.
    bool m_krimbleTail {false};
    int m_krimbleTailWidth {40};
    bool m_krimbleTailPending {false};
    bool m_krimbleTailHasAttach {false};
    bool m_krimbleTailDragging {false};
    bool m_krimbleTailAttachPress {false};
    QRectF m_krimbleTailRect;
    QPointF m_krimbleTailAttach;
    QPointF m_krimbleTailTip;
    QPointF m_krimbleTailPressPos;
    QPainterPath m_krimbleTailPath;   // the tail in image pixels while finishRect runs (empty: no tail)
    bool krimbleTailAllowed() const;
    QPainterPath krimbleShapePath(const QRectF &rect);
    QPainterPath krimbleMakeTail(const QPainterPath &shape, const QPointF &attach, const QPointF &tip) const;
    qreal krimbleViewToPixel(qreal viewLength) const;
    void krimbleUpdateTailArea();
    void krimbleFinishPending(bool withTail);
    void krimbleDropPending();

    void endStroke();
    void cancelStroke();
};

#endif // KIS_TOOL_RECTANGLE_BASE_H
