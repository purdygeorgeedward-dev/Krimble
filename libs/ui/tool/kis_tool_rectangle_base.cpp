/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2009 Boudewijn Rempt <boud@valdyas.org>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "kis_tool_rectangle_base.h"

#include <QtCore/qmath.h>

#include "KisViewManager.h"
#include "kis_canvas2.h"
#include <KisOptionCollectionWidget.h>
#include <KoCanvasBase.h>
#include <KoCanvasController.h>
#include <KoPointerEvent.h>
#include <KoViewConverter.h>
#include <input/kis_extended_modifiers_mapper.h>
#include <kis_icon.h>
#include <QMainWindow>
#include <QStatusBar>
#include <KisViewManager.h>

#include "kis_rectangle_constraint_widget.h"
// 2026-12-06: the Tail option (Krimble)
#include <QCheckBox>
#include <QHBoxLayout>
#include <QSpinBox>
#include <QLineF>
#include <QtMath>
#include <KConfigGroup>
#include <KSharedConfig>
#include <kis_coordinates_converter.h>

KisToolRectangleBase::KisToolRectangleBase(KoCanvasBase * canvas, KisToolRectangleBase::ToolType type, const QCursor & cursor)
    : KisToolShape(canvas, cursor)
    , m_dragStart(0, 0)
    , m_dragEnd(0, 0)
    , m_type(type)
    , m_isRatioForced(false)
    , m_isWidthForced(false)
    , m_isHeightForced(false)
    , m_rotateActive(false)
    , m_forcedRatio(1.0)
    , m_forcedWidth(0)
    , m_forcedHeight(0)
    , m_roundCornersX(0)
    , m_roundCornersY(0)
    , m_referenceAngle(0)
    , m_angle(0)
    , m_angleBuffer(0)
    , m_currentModifiers(Qt::NoModifier)
{
}


QList<QPointer<QWidget> > KisToolRectangleBase::createOptionWidgets()
{
    QList<QPointer<QWidget>> widgetsList = KisToolShape::createOptionWidgets();

    KisRectangleConstraintWidget *widget =
        new KisRectangleConstraintWidget(0, this, showRoundCornersGUI());

    // 2026-12-06 10:17 PM MST (George: "Do shape extras"): the Tail check box and its width, under the box options
    QWidget *krimbleTailRow = nullptr;
    if (krimbleTailAllowed()) {
        krimbleTailRow = new QWidget();
        QHBoxLayout *krimbleTailLayout = new QHBoxLayout(krimbleTailRow);
        krimbleTailLayout->setContentsMargins(0, 0, 0, 0);
        QCheckBox *krimbleTailBox = new QCheckBox(i18n("Tail"), krimbleTailRow);
        QSpinBox *krimbleTailWidthBox = new QSpinBox(krimbleTailRow);
        krimbleTailWidthBox->setRange(2, 4000);
        krimbleTailWidthBox->setPrefix(i18n("Width: "));
        krimbleTailWidthBox->setSuffix(i18n(" px"));
        KConfigGroup krimbleCfg = KSharedConfig::openConfig()->group(toolId());
        m_krimbleTail = krimbleCfg.readEntry("krimbleTail", false);
        m_krimbleTailWidth = qBound(2, krimbleCfg.readEntry("krimbleTailWidth", 40), 4000);
        krimbleTailBox->setChecked(m_krimbleTail);
        krimbleTailWidthBox->setValue(m_krimbleTailWidth);
        krimbleTailWidthBox->setEnabled(m_krimbleTail);
        connect(krimbleTailBox, &QCheckBox::toggled, this, [this, krimbleTailWidthBox](bool on) {
            m_krimbleTail = on;
            krimbleTailWidthBox->setEnabled(on);
            KConfigGroup cfg = KSharedConfig::openConfig()->group(toolId());
            cfg.writeEntry("krimbleTail", on);
            if (!on && m_krimbleTailPending && !m_krimbleTailDragging) krimbleFinishPending(false);
        });
        connect(krimbleTailWidthBox, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int value) {
            m_krimbleTailWidth = value;
            KConfigGroup cfg = KSharedConfig::openConfig()->group(toolId());
            cfg.writeEntry("krimbleTailWidth", value);
            if (m_krimbleTailPending) krimbleUpdateTailArea();
        });
        krimbleTailLayout->addWidget(krimbleTailBox);
        krimbleTailLayout->addWidget(krimbleTailWidthBox, 1);
    }

    if (widgetsList.size() > 0
        && dynamic_cast<KisOptionCollectionWidget *>(
            widgetsList.first().data())) {
        KisOptionCollectionWidget *baseOptions =
            dynamic_cast<KisOptionCollectionWidget *>(
                widgetsList.first().data());
        KisOptionCollectionWidgetWithHeader *sectionRectangle =
            new KisOptionCollectionWidgetWithHeader(widget->windowTitle());
        sectionRectangle->appendWidget("rectangleConstraintWidget", widget);
        if (krimbleTailRow) sectionRectangle->appendWidget("krimbleTailRow", krimbleTailRow);   // 2026-12-06: Tail
        baseOptions->appendWidget("sectionRectangle", sectionRectangle);
    } else {
        widget->setContentsMargins(10, 10, 10, 10);
        widgetsList.append(widget);
        if (krimbleTailRow) {   // 2026-12-06: Tail
            krimbleTailRow->setContentsMargins(10, 0, 10, 10);
            widgetsList.append(krimbleTailRow);
        }
    }

    return widgetsList;
}

void KisToolRectangleBase::constraintsChanged(bool forceRatio, bool forceWidth, bool forceHeight, float ratio, float width, float height)
{
    m_isWidthForced = forceWidth;
    m_isHeightForced = forceHeight;
    m_isRatioForced = forceRatio;

    m_forcedHeight = height;
    m_forcedWidth = width;
    m_forcedRatio = ratio;

    // Avoid division by zero in size calculations
    if (ratio < 0.0001f)
        m_isRatioForced = false;
}

void KisToolRectangleBase::roundCornersChanged(int rx, int ry)
{
    m_roundCornersX = rx;
    m_roundCornersY = ry;
}

static void krimbleShowSizeInStatusBar(KisCanvas2 *kisCanvas, const QString &text)
{
    QMainWindow *krimbleWindow = qobject_cast<QMainWindow*>(kisCanvas->viewManager()->mainWindowAsQWidget());
    if (krimbleWindow && krimbleWindow->statusBar()) krimbleWindow->statusBar()->showMessage(QString(text).replace(QLatin1Char('\n'), QStringLiteral("   ")), 1000);
}

void KisToolRectangleBase::showSize()
{
    KisCanvas2 *kisCanvas =dynamic_cast<KisCanvas2*>(canvas());
    KIS_SAFE_ASSERT_RECOVER_RETURN(kisCanvas);
    krimbleShowSizeInStatusBar(kisCanvas, i18n("Width: %1 px\nHeight: %2 px"
                                               , createRect(m_dragStart, m_dragEnd).width()
                                               , createRect(m_dragStart, m_dragEnd).height()));

}
void KisToolRectangleBase::paint(QPainter& gc, const KoViewConverter &converter)
{
    // 2026-12-06 (Tail): a box or oval waiting for its tail shows its outline, with the tail once one is started
    if (m_krimbleTailPending) {
        QPainterPath krimbleOutline = krimbleShapePath(m_krimbleTailRect);
        if (m_krimbleTailHasAttach) {
            krimbleOutline = krimbleOutline.united(krimbleMakeTail(krimbleOutline, m_krimbleTailAttach, m_krimbleTailTip));
        }
        paintToolOutline(&gc, pixelToView(krimbleOutline));
        KisToolPaint::paint(gc, converter);
        return;
    }
    if(mode() == KisTool::PAINT_MODE) {
        paintRectangle(gc, createRect(m_dragStart, m_dragEnd));
    }

    KisToolPaint::paint(gc, converter);
}

void KisToolRectangleBase::activate(const QSet<KoShape *> &shapes)
{
    KisToolShape::activate(shapes);

    Q_EMIT sigRequestReloadConfig();
}

void KisToolRectangleBase::deactivate()
{
    krimbleDropPending();   // 2026-12-06 (Tail): a shape still waiting for its tail is dropped, as a stroke in progress is
    cancelStroke();
    KisToolShape::deactivate();
}

void KisToolRectangleBase::keyPressEvent(QKeyEvent *event) {
    const Qt::Key key = KisExtendedModifiersMapper::workaroundShiftAltMetaHell(event);

    if (key == Qt::Key_Control) {
        m_currentModifiers |= Qt::ControlModifier;
    } else if (key == Qt::Key_Shift) {
        m_currentModifiers |= Qt::ShiftModifier;
    } else if (key == Qt::Key_Alt) {
        m_currentModifiers |= Qt::AltModifier;
    }

    KisToolShape::keyPressEvent(event);
}

void KisToolRectangleBase::keyReleaseEvent(QKeyEvent *event) {
    const Qt::Key key = KisExtendedModifiersMapper::workaroundShiftAltMetaHell(event);

    if (key == Qt::Key_Control) {
        m_currentModifiers &= ~Qt::ControlModifier;
    } else if (key == Qt::Key_Shift) {
        m_currentModifiers &= ~Qt::ShiftModifier;
    } else if (key == Qt::Key_Alt) {
        m_currentModifiers &= ~Qt::AltModifier;
    }

    KisToolShape::keyReleaseEvent(event);
}

void KisToolRectangleBase::beginPrimaryAction(KoPointerEvent *event)
{
    NodePaintAbility paintability = nodePaintAbility();
    if ((m_type == PAINT && (!nodeEditable() || paintability == UNPAINTABLE || paintability  == KisToolPaint::CLONE || paintability == KisToolPaint::MYPAINTBRUSH_UNPAINTABLE)) || (m_type == SELECT && !selectionEditable())) {

        if (paintability == KisToolPaint::CLONE){
            KisCanvas2 * kiscanvas = static_cast<KisCanvas2*>(canvas());
            QString message = i18n("This tool cannot paint on clone layers.  Please select a paint or vector layer or mask.");
            kiscanvas->viewManager()->showFloatingMessage(message, koIcon("object-locked"));
        }

        if (paintability == KisToolPaint::MYPAINTBRUSH_UNPAINTABLE) {
            KisCanvas2 * kiscanvas = static_cast<KisCanvas2*>(canvas());
            QString message = i18n("The MyPaint Brush Engine is not available for this colorspace");
            kiscanvas->viewManager()->showFloatingMessage(message, koIcon("object-locked"));
        }

        event->ignore();
        return;
    }
    // 2026-12-06 (Tail): while a box or oval waits for its tail, a press near its outline starts the tail there,
    // a press after that sets the tip, and a press anywhere else paints the shape with no tail
    if (m_krimbleTailPending) {
        const QPointF krimblePos = convertToPixelCoord(event);
        m_krimbleTailPressPos = krimblePos;
        if (!m_krimbleTailHasAttach) {
            const QPainterPath krimbleShape = krimbleShapePath(m_krimbleTailRect);
            qreal krimbleBest = 1e30;
            QPointF krimbleNearest;
            for (int i = 0; i <= 720; ++i) {
                const QPointF p = krimbleShape.pointAtPercent(i / 720.0);
                const qreal d = QLineF(p, krimblePos).length();
                if (d < krimbleBest) { krimbleBest = d; krimbleNearest = p; }
            }
            if (krimbleBest > krimbleViewToPixel(36.0)) {   // about a fingertip from the outline
                krimbleFinishPending(false);
                event->accept();
                return;
            }
            m_krimbleTailHasAttach = true;
            m_krimbleTailAttachPress = true;
            m_krimbleTailAttach = krimbleNearest;
        } else {
            m_krimbleTailAttachPress = false;
        }
        m_krimbleTailTip = krimblePos;
        m_krimbleTailDragging = true;
        setMode(KisTool::PAINT_MODE);
        krimbleUpdateTailArea();
        event->accept();
        return;
    }

    setMode(KisTool::PAINT_MODE);
    beginShape();

    m_currentModifiers = Qt::NoModifier;

    QPointF pos = convertToPixelCoordAndSnap(event, QPointF(), false);
    m_dragStart = m_dragCenter = pos;
    m_angle = m_angleBuffer = 0;
    m_rotateActive = false;

    QSizeF area = QSizeF(0,0);

    applyConstraints(area, false);

    m_dragEnd.setX(m_dragStart.x() + area.width());
    m_dragEnd.setY(m_dragStart.y() + area.height());

    m_dragCenter = QPointF((m_dragStart.x() + m_dragEnd.x()) / 2,
                           (m_dragStart.y() + m_dragEnd.y()) / 2);
    showSize();
    event->accept();
}

bool KisToolRectangleBase::isFixedSize() {
  if (m_isWidthForced && m_isHeightForced) return true;
  if (m_isRatioForced && (m_isWidthForced || m_isHeightForced)) return true;

  return false;
}

void KisToolRectangleBase::applyConstraints(QSizeF &area, bool overrideRatio) {
  if (m_isWidthForced) {
    area.setWidth(m_forcedWidth);
  }
  if (m_isHeightForced) {
    area.setHeight(m_forcedHeight);
  }

  if (m_isHeightForced && m_isWidthForced) return;

  if (m_isRatioForced || overrideRatio) {
    float ratio = m_isRatioForced ? m_forcedRatio : 1.0f;

    if (m_isWidthForced) {
      area.setHeight(area.width() / ratio);
    } else {
      area.setWidth(area.height() * ratio);
    }
  }
}

void KisToolRectangleBase::continuePrimaryAction(KoPointerEvent *event)
{
    CHECK_MODE_SANITY_OR_RETURN(KisTool::PAINT_MODE);

    if (m_krimbleTailDragging) {   // 2026-12-06 (Tail): the tip follows the finger
        m_krimbleTailTip = convertToPixelCoord(event);
        krimbleUpdateTailArea();
        return;
    }

    bool constraintToggle = m_currentModifiers & Qt::ShiftModifier;
    bool translateMode = m_currentModifiers & Qt::AltModifier;
    bool expandFromCenter = m_currentModifiers & Qt::ControlModifier;

    bool rotateMode = expandFromCenter && translateMode;
    bool fixedSize = isFixedSize() && !constraintToggle;

    QPointF pos = convertToPixelCoordAndSnap(event, QPointF(), false);

    if (rotateMode) {
        QPointF angleVector;
        if (!m_rotateActive) {
            m_rotateActive = true;
            angleVector = (fixedSize)? m_dragEnd: pos;
            angleVector -= m_dragStart;
            m_referenceAngle = atan2(angleVector.y(), angleVector.x());
        }
        angleVector = pos - m_dragStart;
        qreal a2 = atan2(angleVector.y(), angleVector.x());
        m_angleBuffer = a2 - m_referenceAngle;
    } else {
        m_rotateActive = false;
        m_angle += m_angleBuffer;
        m_angleBuffer = 0;
    }

    if (fixedSize && !rotateMode) {
      m_dragStart = pos;
    } else if (translateMode && !rotateMode) {
      QPointF trans = pos - m_dragEnd;
      m_dragStart += trans;
      m_dragEnd += trans;

    }

    QPointF diag = pos - m_dragStart;
    QTransform t1, t2;
    t1.rotateRadians(-getRotationAngle());
    QPointF baseDiag = t1.map(diag);
    QSizeF area = QSizeF(fabs(baseDiag.x()), fabs(baseDiag.y()));

    bool overrideRatio = constraintToggle && !(m_isHeightForced || m_isWidthForced || m_isRatioForced);
    if (!constraintToggle || overrideRatio) {
      applyConstraints(area, overrideRatio);
    }

    baseDiag = QPointF(
      (baseDiag.x() < 0) ? -area.width() : area.width(),
      (baseDiag.y() < 0) ? -area.height() : area.height()
    );

    t2.rotateRadians(getRotationAngle());
    diag = t2.map(baseDiag);

    // resize around center point?
    if (expandFromCenter && !fixedSize && !rotateMode) {
      m_dragStart = m_dragCenter - diag / 2;
      m_dragEnd = m_dragCenter + diag / 2;
    } else {
      m_dragEnd = m_dragStart + diag;
    }

    if(!translateMode) {
        showSize();
    }
    else {
        KisCanvas2 *kisCanvas =dynamic_cast<KisCanvas2*>(canvas());
        KIS_ASSERT(kisCanvas);
        kisCanvas->viewManager()->showFloatingMessage(i18n("X: %1 px\nY: %2 px"
                                                           , QString::number(m_dragStart.x(), 'f', 1)
                                                           , QString::number(m_dragStart.y(), 'f', 1)), QIcon(), 1000
                                                           , KisFloatingMessage::High,  Qt::AlignLeft | Qt::TextWordWrap | Qt::AlignVCenter);
    }
    updateArea();
    m_dragCenter = QPointF((m_dragStart.x() + m_dragEnd.x()) / 2,
                           (m_dragStart.y() + m_dragEnd.y()) / 2);

    KisToolPaint::requestUpdateOutline(event->point, event);
}

void KisToolRectangleBase::endPrimaryAction(KoPointerEvent *event)
{
    CHECK_MODE_SANITY_OR_RETURN(KisTool::PAINT_MODE);

    // 2026-12-06 (Tail): letting go after a drag sets the tip and paints the shape with its tail; a tap on the outline
    // (no drag) only marks where the tail starts and waits for a second tap at the tip
    if (m_krimbleTailDragging) {
        m_krimbleTailDragging = false;
        setMode(KisTool::HOVER_MODE);
        if (!event->spontaneous()) {
            m_krimbleTailHasAttach = false;
            krimbleUpdateTailArea();
            event->accept();
            return;
        }
        m_krimbleTailTip = convertToPixelCoord(event);
        const bool krimbleWasTap = QLineF(m_krimbleTailPressPos, m_krimbleTailTip).length() < krimbleViewToPixel(12.0);
        if (m_krimbleTailAttachPress && krimbleWasTap) {
            krimbleUpdateTailArea();
        } else {
            krimbleFinishPending(true);
        }
        event->accept();
        return;
    }
    // If the event was not originated by the user releasing the button
    // (for example due to the canvas loosing focus), then we just cancel the
    // operation. This prevents some issues with shapes being added after
    // the image was closed while the shape was being made
    if (event->spontaneous()) {
        endStroke();
    } else {
        cancelStroke();
    }
    event->accept();
}

void KisToolRectangleBase::requestStrokeEnd()
{
    if (m_krimbleTailPending && !m_krimbleTailDragging) {   // 2026-12-06 (Tail): finish the waiting shape with no tail
        krimbleFinishPending(false);
        return;
    }
    if (mode() != KisTool::PAINT_MODE) {
        return;
    }
    endStroke();
}

void KisToolRectangleBase::requestStrokeCancellation()
{
    if (m_krimbleTailPending) {   // 2026-12-06 (Tail): cancel drops the waiting shape
        krimbleDropPending();
        return;
    }
    if (mode() != KisTool::PAINT_MODE) {
        return;
    }
    cancelStroke();
}

void KisToolRectangleBase::endStroke()
{
    setMode(KisTool::HOVER_MODE);
    updateArea();
    // 2026-12-06 (Tail): with Tail on, the box or oval waits for its tail before it is painted
    const QRectF krimbleRect = createRect(m_dragStart, m_dragEnd);
    if (m_krimbleTail && krimbleTailAllowed() && krimbleRect.width() >= 1.0 && krimbleRect.height() >= 1.0) {
        m_krimbleTailPending = true;
        m_krimbleTailHasAttach = false;
        m_krimbleTailDragging = false;
        m_krimbleTailRect = krimbleRect;
        krimbleUpdateTailArea();
        KisCanvas2 *krimbleCanvas = dynamic_cast<KisCanvas2*>(canvas());
        if (krimbleCanvas) {
            krimbleCanvas->viewManager()->showFloatingMessage(
                i18n("Tap the outline where the tail starts and drag to its tip. Tap elsewhere for no tail."),
                QIcon(), 2500, KisFloatingMessage::High);
        }
        return;   // endShape() runs when the shape is finished
    }
    finishRect(krimbleRect, m_roundCornersX, m_roundCornersY);
    endShape();
}

// 2026-12-06 10:17 PM MST (George: "Do shape extras"): the Tail option, for the Rectangle and Ellipse tools only
bool KisToolRectangleBase::krimbleTailAllowed() const
{
    return m_type == PAINT && (objectName() == QLatin1String("tool_rectangle") || objectName() == QLatin1String("tool_ellipse"));
}

// the outline that finishRect paints (a rounded box when Round X or Y is set), rotated, in image pixels
QPainterPath KisToolRectangleBase::krimbleShapePath(const QRectF &rect)
{
    QPainterPath path;
    if (showRoundCornersGUI()) {
        if (m_roundCornersX > 0 || m_roundCornersY > 0) {
            path.addRoundedRect(rect, m_roundCornersX, m_roundCornersY);
        } else {
            path.addRect(rect);
        }
    } else {
        path.addEllipse(rect);
    }
    getRotatedPath(path, rect.center(), getRotationAngle());
    return path;
}

// a triangle from two points on the outline, Tail Width apart along it, to the tip; joined with the box or oval it
// gives one outline
QPainterPath KisToolRectangleBase::krimbleMakeTail(const QPainterPath &shape, const QPointF &attach, const QPointF &tip) const
{
    const qreal length = shape.length();
    if (length <= 1.0 || QLineF(attach, tip).length() < 1.0) return QPainterPath();
    qreal bestPercent = 0.0;
    qreal best = 1e30;
    for (int i = 0; i <= 720; ++i) {
        const qreal t = i / 720.0;
        const qreal d = QLineF(shape.pointAtPercent(t), attach).length();
        if (d < best) { best = d; bestPercent = t; }
    }
    const qreal half = qMin<qreal>(0.5 * m_krimbleTailWidth, 0.25 * length) / length;
    auto wrap = [](qreal t) { t = std::fmod(t, 1.0); if (t < 0.0) t += 1.0; return t; };
    // the two base points are moved a little inside, so the tail overlaps the shape (a box's straight edge only
    // touched it, and the join came out as two outlines)
    const QPointF centre = shape.boundingRect().center();
    auto inside = [&](const QPointF &b) {
        const QLineF toCentre(b, centre);
        if (toCentre.length() <= 0.0) return b;
        const qreal k = qMin<qreal>(0.25 * m_krimbleTailWidth, 0.5 * toCentre.length());
        return b + (centre - b) * (k / toCentre.length());
    };
    QPolygonF triangle;
    triangle << inside(shape.pointAtPercent(wrap(bestPercent - half))) << tip << inside(shape.pointAtPercent(wrap(bestPercent + half)));
    QPainterPath tail;
    tail.addPolygon(triangle);
    tail.closeSubpath();
    return tail;
}

qreal KisToolRectangleBase::krimbleViewToPixel(qreal viewLength) const
{
    KisCanvas2 *krimbleCanvas = dynamic_cast<KisCanvas2*>(canvas());
    if (!krimbleCanvas) return viewLength;
    const qreal zoom = krimbleCanvas->coordinatesConverter()->effectiveZoom();
    return viewLength / qMax<qreal>(0.0001, zoom);
}

void KisToolRectangleBase::krimbleUpdateTailArea()
{
    QRectF area = m_krimbleTailRect;
    if (m_krimbleTailHasAttach) area |= QRectF(m_krimbleTailTip, QSizeF(1, 1));
    const qreal margin = m_krimbleTailWidth + krimbleViewToPixel(40.0) + qMax(m_krimbleTailRect.width(), m_krimbleTailRect.height());
    canvas()->updateCanvas(convertToPt(area.adjusted(-margin, -margin, margin, margin)));
}

void KisToolRectangleBase::krimbleFinishPending(bool withTail)
{
    if (!m_krimbleTailPending) return;
    m_krimbleTailPath = (withTail && m_krimbleTailHasAttach)
        ? krimbleMakeTail(krimbleShapePath(m_krimbleTailRect), m_krimbleTailAttach, m_krimbleTailTip)
        : QPainterPath();
    krimbleUpdateTailArea();
    m_krimbleTailPending = false;
    m_krimbleTailHasAttach = false;
    m_krimbleTailDragging = false;
    setMode(KisTool::HOVER_MODE);
    finishRect(m_krimbleTailRect, m_roundCornersX, m_roundCornersY);
    m_krimbleTailPath = QPainterPath();
    endShape();
}

void KisToolRectangleBase::krimbleDropPending()
{
    if (!m_krimbleTailPending) return;
    krimbleUpdateTailArea();
    m_krimbleTailPending = false;
    m_krimbleTailHasAttach = false;
    m_krimbleTailDragging = false;
    m_krimbleTailPath = QPainterPath();
    setMode(KisTool::HOVER_MODE);
    endShape();
}

void KisToolRectangleBase::cancelStroke()
{
    setMode(KisTool::HOVER_MODE);
    updateArea();
    endShape();
}

QRectF KisToolRectangleBase::createRect(const QPointF &start, const QPointF &end)
{
    QTransform t;
    t.translate(start.x(), start.y());
    t.rotateRadians(-getRotationAngle());
    t.translate(-start.x(), -start.y());
    const QTransform tInv = t.inverted();

    const QPointF end1 = t.map(end);
    const QPointF newStart(qRound(start.x()), qRound(start.y()));
    const QPointF newEnd(qRound(end1.x()), qRound(end1.y()));
    const QPointF newCenter = (newStart + newEnd) / 2.0;
   
    QRectF result(newStart, newEnd);
    result.moveCenter(tInv.map(newCenter));

    return result.normalized();
}

bool KisToolRectangleBase::showRoundCornersGUI() const
{
    return true;
}

void KisToolRectangleBase::paintRectangle(QPainter &gc, const QRectF &imageRect)
{
    KIS_ASSERT_RECOVER_RETURN(canvas());

    const QRect viewRect = pixelToView(imageRect).toAlignedRect();

    KisCanvas2 *kritaCanvas = dynamic_cast<KisCanvas2*>(canvas());
    KIS_SAFE_ASSERT_RECOVER_RETURN(kritaCanvas);

    const KisCoordinatesConverter *converter = kritaCanvas->coordinatesConverter();
    const qreal roundCornersX = converter->effectiveZoom() * m_roundCornersX;
    const qreal roundCornersY = converter->effectiveZoom() * m_roundCornersY;

    QPainterPath path;
    if (m_roundCornersX > 0 || m_roundCornersY > 0) {
        path.addRoundedRect(viewRect,
                            roundCornersX, roundCornersY);
    } else {
        path.addRect(viewRect);
    }

    getRotatedPath(path, viewRect.center(), getRotationAngle());
    path.addPath(drawX(pixelToView(m_dragStart)));
    path.addPath(drawX(pixelToView(m_dragCenter)));
    paintToolOutline(&gc, path);
}

void KisToolRectangleBase::updateArea() {
    const QRectF bound = createRect(m_dragStart, m_dragEnd);

    canvas()->updateCanvas(convertToPt(bound).adjusted(-100, -100, +200, +200));

    Q_EMIT rectangleChanged(bound);
}

qreal KisToolRectangleBase::getRotationAngle() {
    return m_angle + m_angleBuffer;
}

QPainterPath KisToolRectangleBase::drawX(const QPointF &pt) {
    QPainterPath path;
    path.moveTo(QPointF(pt.x() - 5.0, pt.y() - 5.0)); path.lineTo(QPointF(pt.x() + 5.0, pt.y() + 5.0));
    path.moveTo(QPointF(pt.x() - 5.0, pt.y() + 5.0)); path.lineTo(QPointF(pt.x() + 5.0, pt.y() - 5.0));
    return path;
}

void KisToolRectangleBase::getRotatedPath(QPainterPath &path, const QPointF &center, const qreal &angle) {
    QTransform t;
    t.translate(center.x(), center.y());
    t.rotateRadians(angle);
    t.translate(-center.x(), -center.y());

    path = t.map(path);
}
