/*
 *  kis_tool_gradient.cc - part of Krita
 *
 *  SPDX-FileCopyrightText: 2002 Patrick Julien <freak@codepimps.org>
 *  SPDX-FileCopyrightText: 2003 Boudewijn Rempt <boud@valdyas.org>
 *  SPDX-FileCopyrightText: 2004-2007 Adrian Page <adrian@pagenet.plus.com>
 *  SPDX-FileCopyrightText: 2021 L. E. Segovia <amy@amyspark.me>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "kis_tool_gradient.h"

#include <cfloat>

#include <QApplication>
#include <QPainter>
#include <QLabel>
#include <QLayout>
#include <QCheckBox>

#include <kis_transaction.h>
#include <kis_debug.h>
#include <klocalizedstring.h>
#include <kcombobox.h>


#include <KoPointerEvent.h>
#include <KoCanvasBase.h>
#include <KoViewConverter.h>
#include <KoUpdater.h>
#include <KoProgressUpdater.h>

#include <kis_gradient_painter.h>
#include <kis_painter.h>
#include <kis_canvas_resource_provider.h>
#include <kis_layer.h>
#include <kis_selection.h>
#include <kis_paint_layer.h>

#include <canvas/kis_canvas2.h>
#include <KisViewManager.h>
#include <widgets/kis_cmb_composite.h>
#include <widgets/gradient/KisGradientChooser.h>
#include <kis_slider_spin_box.h>
#include <kis_cursor.h>
#include <kis_config.h>
#include "kis_resources_snapshot.h"
#include "kis_command_utils.h"
#include "kis_processing_applicator.h"
#include "kis_processing_visitor.h"
// 2026-12-06: multi-point gradient (Krimble)
#include <QPushButton>
#include <QHBoxLayout>
#include <QLineF>
#include <QtMath>
#include <KoColor.h>
#include <KoColorSpace.h>
#include <KoColorSpaceRegistry.h>
#include <kis_sequential_iterator.h>
#include <kis_paint_device.h>
#include <kis_default_bounds.h>
#include <kis_coordinates_converter.h>
#include <kis_image.h>

namespace {
// 2026-12-06 10:45 PM MST (George: "multi point gradient tool"): the color of the multi-point gradient at one spot.
// mode 1 (Path): the colors run along the line through the points in the order they were placed; each spot takes the
// color of the nearest place on that line. mode 2 (Spread): each point's color spreads out in every direction and
// blends with the others by distance (inverse distance squared).
struct KrimbleFieldPoint { qreal x, y; float r, g, b, a; };

inline void krimbleFieldColor(const QVector<KrimbleFieldPoint> &pts, const QVector<qreal> &cumulative, int mode,
                              qreal px, qreal py, float &r, float &g, float &b, float &a)
{
    const int n = pts.size();
    if (n == 1) { r = pts[0].r; g = pts[0].g; b = pts[0].b; a = pts[0].a; return; }
    if (mode == 1) {
        qreal bestD = 1e300; int bestSeg = 0; qreal bestT = 0.0;
        for (int i = 0; i + 1 < n; ++i) {
            const qreal ax = pts[i].x, ay = pts[i].y;
            const qreal dx = pts[i + 1].x - ax, dy = pts[i + 1].y - ay;
            const qreal len2 = dx * dx + dy * dy;
            qreal t = len2 > 0.0 ? ((px - ax) * dx + (py - ay) * dy) / len2 : 0.0;
            t = qBound<qreal>(0.0, t, 1.0);
            const qreal qx = ax + t * dx - px, qy = ay + t * dy - py;
            const qreal d = qx * qx + qy * qy;
            if (d < bestD) { bestD = d; bestSeg = i; bestT = t; }
        }
        Q_UNUSED(cumulative);
        const KrimbleFieldPoint &p0 = pts[bestSeg];
        const KrimbleFieldPoint &p1 = pts[bestSeg + 1];
        const float t = float(bestT);
        r = p0.r + (p1.r - p0.r) * t; g = p0.g + (p1.g - p0.g) * t;
        b = p0.b + (p1.b - p0.b) * t; a = p0.a + (p1.a - p0.a) * t;
        return;
    }
    double sw = 0.0, sr = 0.0, sg = 0.0, sb = 0.0, sa = 0.0;
    for (int i = 0; i < n; ++i) {
        const qreal dx = pts[i].x - px, dy = pts[i].y - py;
        const qreal d2 = dx * dx + dy * dy;
        if (d2 < 0.25) { r = pts[i].r; g = pts[i].g; b = pts[i].b; a = pts[i].a; return; }
        const double w = 1.0 / d2;
        sw += w; sr += w * pts[i].r; sg += w * pts[i].g; sb += w * pts[i].b; sa += w * pts[i].a;
    }
    r = float(sr / sw); g = float(sg / sw); b = float(sb / sw); a = float(sa / sw);
}

QVector<KrimbleFieldPoint> krimbleFieldPoints(const QVector<KisToolGradient::KrimbleGradientPoint> &points)
{
    QVector<KrimbleFieldPoint> pts;
    pts.reserve(points.size());
    for (const auto &p : points) {
        pts.append({p.pos.x(), p.pos.y(), float(p.color.redF()), float(p.color.greenF()), float(p.color.blueF()), float(p.color.alphaF())});
    }
    return pts;
}
}


KisToolGradient::KisToolGradient(KoCanvasBase * canvas)
        : KisToolPaint(canvas, KisCursor::loadWithSize("tool_gradient_cursor.svg", 32, 32, 6, 6))
{
    setObjectName("tool_gradient");

    m_startPos = QPointF(0, 0);
    m_endPos = QPointF(0, 0);

    m_dither = false;
    m_reverse = false;
    m_shape = KisGradientPainter::GradientShapeLinear;
    m_repeat = KisGradientPainter::GradientRepeatNone;
    m_antiAliasThreshold = 0.2;

    KisCanvas2 *kritaCanvas = dynamic_cast<KisCanvas2*>(canvas);

    connect(kritaCanvas->viewManager()->canvasResourceProvider(), SIGNAL(sigEffectiveCompositeOpChanged()), SLOT(resetCursorStyle()));

    // 2026-12-06 (multi-point gradient): picking a color while a point is selected gives that point the color
    connect(kritaCanvas->viewManager()->canvasResourceProvider(), &KisCanvasResourceProvider::sigFGColorChanged, this,
            [this](const KoColor &color) {
                if (krimbleMultiMode() && m_krimbleSelected >= 0 && m_krimbleSelected < m_krimblePoints.size()) {
                    m_krimblePoints[m_krimbleSelected].color = color.toQColor();
                    krimbleUpdatePoints();
                }
            });
}

KisToolGradient::~KisToolGradient()
{
}

void KisToolGradient::resetCursorStyle()
{
    if (isEraser()) {
        useCursor(KisCursor::loadWithSize("tool_gradient_eraser_cursor.svg", 32, 32, 6, 6));
    } else {
        KisToolPaint::resetCursorStyle();
    }

    overrideCursorIfNotEditable();
}

void KisToolGradient::activate(const QSet<KoShape*> &shapes)
{
    KisToolPaint::activate(shapes);
    m_configGroup =  KSharedConfig::openConfig()->group(toolId());
}

void KisToolGradient::paint(QPainter &painter, const KoViewConverter &converter)
{
    // 2026-12-06 (multi-point gradient): a live preview of the fill over the image, the line through the points
    // (Path), and each point as a dot in its color; the selected point has a wider ring
    if (krimbleMultiMode() && !m_krimblePoints.isEmpty() && image()) {
        const QRect imageRect = image()->bounds();
        const int longest = qMax(imageRect.width(), imageRect.height());
        if (longest > 0) {
            const qreal scale = qMin<qreal>(1.0, 160.0 / longest);
            const int pw = qMax(1, qRound(imageRect.width() * scale)), ph = qMax(1, qRound(imageRect.height() * scale));
            QImage preview(pw, ph, QImage::Format_ARGB32);
            const QVector<KrimbleFieldPoint> pts = krimbleFieldPoints(m_krimblePoints);
            const QVector<qreal> none;
            for (int y = 0; y < ph; ++y) {
                QRgb *line = reinterpret_cast<QRgb *>(preview.scanLine(y));
                for (int x = 0; x < pw; ++x) {
                    float r, g, b, a;
                    krimbleFieldColor(pts, none, krimbleMultiMode(), imageRect.x() + (x + 0.5) / scale, imageRect.y() + (y + 0.5) / scale, r, g, b, a);
                    line[x] = qRgba(qRound(r * 255), qRound(g * 255), qRound(b * 255), qRound(a * 255));
                }
            }
            painter.save();
            painter.setOpacity(0.7);
            painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
            painter.drawImage(pixelToView(QRectF(imageRect)), preview);
            painter.restore();
        }
        if (krimbleMultiMode() == 1 && m_krimblePoints.size() > 1) {
            QPainterPath chain;
            chain.moveTo(pixelToView(m_krimblePoints.first().pos));
            for (int i = 1; i < m_krimblePoints.size(); ++i) chain.lineTo(pixelToView(m_krimblePoints[i].pos));
            paintToolOutline(&painter, chain);
        }
        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        for (int i = 0; i < m_krimblePoints.size(); ++i) {
            const QPointF c = pixelToView(m_krimblePoints[i].pos);
            const qreal radius = (i == m_krimbleSelected) ? 13.0 : 9.0;
            painter.setPen(QPen(Qt::black, (i == m_krimbleSelected) ? 4.0 : 2.0));
            painter.setBrush(m_krimblePoints[i].color);
            painter.drawEllipse(c, radius, radius);
            painter.setPen(QPen(Qt::white, 1.5));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(c, radius + 2.0, radius + 2.0);
        }
        painter.restore();
        KisToolPaint::paint(painter, converter);
        return;
    }
    if (mode() == KisTool::PAINT_MODE && m_startPos != m_endPos) {
        paintLine(painter);
    }
    KisToolPaint::paint(painter, converter);
}

void KisToolGradient::beginPrimaryAction(KoPointerEvent *event)
{
    if (!nodeEditable()) {
        event->ignore();
        return;
    }

    // 2026-12-06 (multi-point gradient): a tap on a point selects it (and a drag moves it); a tap anywhere else adds a
    // point there in the foreground color
    if (krimbleMultiMode()) {
        const QPointF pos = convertToPixelCoord(event);
        int hit = krimblePointAt(pos);
        if (hit < 0) {
            KrimbleGradientPoint point;
            point.pos = pos;
            point.color = canvas()->resourceManager()->foregroundColor().toQColor();
            m_krimblePoints.append(point);
            hit = m_krimblePoints.size() - 1;
        }
        m_krimbleSelected = hit;
        m_krimbleDragging = true;
        setMode(KisTool::PAINT_MODE);
        krimbleUpdatePoints();
        event->accept();
        return;
    }

    setMode(KisTool::PAINT_MODE);

    m_startPos = convertToPixelCoordAndSnap(event, QPointF(), false);
    m_endPos = m_startPos;
}

void KisToolGradient::continuePrimaryAction(KoPointerEvent *event)
{
    /**
     * TODO: The gradient tool is still not in strokes, so the end of
     *       its action can call processEvent(), which would result in
     *       nested event handler calls. Please uncomment this line
     *       when the tool is ported to strokes.
     */
    //CHECK_MODE_SANITY_OR_RETURN(KisTool::PAINT_MODE);

    if (m_krimbleDragging) {   // 2026-12-06 (multi-point gradient): move the selected point
        if (m_krimbleSelected >= 0 && m_krimbleSelected < m_krimblePoints.size()) {
            m_krimblePoints[m_krimbleSelected].pos = convertToPixelCoord(event);
            krimbleUpdatePoints();
        }
        return;
    }

    // First ensure the old guideline is deleted
    updateGuideline();

    QPointF pos = convertToPixelCoordAndSnap(event, QPointF(), false);

    if (event->modifiers() == Qt::ShiftModifier) {
        m_endPos = straightLine(pos);
    } else {
        m_endPos = pos;
    }

    updateGuideline();
}

void KisToolGradient::endPrimaryAction(KoPointerEvent *event)
{
    Q_UNUSED(event);
    CHECK_MODE_SANITY_OR_RETURN(KisTool::PAINT_MODE);
    setMode(KisTool::HOVER_MODE);

    if (m_krimbleDragging) {   // 2026-12-06 (multi-point gradient): the point stays where it was let go; nothing is painted yet
        m_krimbleDragging = false;
        krimbleUpdatePoints();
        return;
    }
    if (krimbleMultiMode()) return;

    if (!currentNode())
        return;

    if (m_startPos == m_endPos) {
        return;
    }

    KisImageSP image = this->image();

    KisResourcesSnapshotSP resources =
        new KisResourcesSnapshot(image, currentNode(), this->canvas()->resourceManager());

    if (image && resources->currentNode()->paintDevice()) {
        KUndo2MagicString actionName = kundo2_i18n("Gradient");
        KisProcessingApplicator applicator(image, resources->currentNode(),
                                           KisProcessingApplicator::NONE,
                                           KisImageSignalVector(),
                                           actionName);

        applicator.applyCommand(
            new KisCommandUtils::LambdaCommand(
                [resources, startPos = m_startPos, endPos = m_endPos,
                 shape = m_shape, repeat = m_repeat, reverse = m_reverse,
                 antiAliasThreshold = m_antiAliasThreshold, dither = m_dither] () mutable {

                    KisNodeSP node = resources->currentNode();
                    KisPaintDeviceSP device = node->paintDevice();
                    KisProcessingVisitor::ProgressHelper helper(node);
                    const QRect bounds = device->defaultBounds()->bounds();

                    KisGradientPainter painter(device, resources->activeSelection());
                    resources->setupPainter(&painter);
                    painter.setProgress(helper.updater());

                    painter.beginTransaction();

                    painter.setGradientShape(shape);
                    painter.paintGradient(startPos, endPos,
                                          repeat, antiAliasThreshold,
                                          reverse, 0, 0,
                                          bounds.width(), bounds.height(),
                                          dither);

                    return painter.endAndTakeTransaction();
                }));
        applicator.end();
    }

    updateGuideline();
}

QPointF KisToolGradient::straightLine(QPointF point)
{
    QPointF comparison = point - m_startPos;
    QPointF result;

    if (fabs(comparison.x()) > fabs(comparison.y())) {
        result.setX(point.x());
        result.setY(m_startPos.y());
    } else {
        result.setX(m_startPos.x());
        result.setY(point.y());
    }

    return result;
}

void KisToolGradient::paintLine(QPainter& gc)
{
    QPointF viewStartPos = pixelToView(m_startPos);
    QPointF viewStartEnd = pixelToView(m_endPos);

    if (canvas()) {
        QPainterPath path;
        path.moveTo(viewStartPos);
        path.lineTo(viewStartEnd);
        paintToolOutline(&gc, path);
    }
}

void KisToolGradient::updateGuideline()
{
    if (canvas()) {
        QRectF bound(m_startPos, m_endPos);
        canvas()->updateCanvas(convertToPt(bound.normalized().adjusted(-3, -3, 3, 3)));
    }
}

QWidget* KisToolGradient::createOptionWidget()
{
    QWidget *widget = KisToolPaint::createOptionWidget();
    Q_CHECK_PTR(widget);
    widget->setObjectName(toolId() + " option widget");


    // Make sure to create the connections last after everything is set up. The initialized values
    // won't be loaded from the configuration file if you add the widget before the connection
    m_lbShape = new QLabel(i18n("Shape:"), widget);
    m_cmbShape = new KComboBox(widget);
    m_cmbShape->setObjectName("shape_combo");
    m_cmbShape->addItem(i18nc("the gradient will be drawn linearly", "Linear"));
    m_cmbShape->addItem(i18nc("the gradient will be drawn bilinearly", "Bi-Linear"));
    m_cmbShape->addItem(i18nc("the gradient will be drawn radially", "Radial"));
    m_cmbShape->addItem(i18nc("the gradient will be drawn in a square around a centre", "Square"));
    m_cmbShape->addItem(i18nc("the gradient will be drawn as an asymmetric cone", "Conical"));
    m_cmbShape->addItem(i18nc("the gradient will be drawn as a symmetric cone", "Conical Symmetric"));
    m_cmbShape->addItem(i18nc("the gradient will be drawn as a spiral", "Spiral"));
    m_cmbShape->addItem(i18nc("the gradient will be drawn as a reverse spiral", "Reverse Spiral"));
    m_cmbShape->addItem(i18nc("the gradient will be drawn in a selection outline", "Shaped"));
    // 2026-12-06 (George: "multi point gradient tool"): the two multi-point shapes
    m_cmbShape->addItem(i18nc("the gradient runs through tapped points in order", "Multi-point Path"));
    m_cmbShape->addItem(i18nc("each tapped point's color spreads in all directions", "Multi-point Spread"));
#ifdef Q_OS_ANDROID
    addOptionWidgetOption(m_lbShape);
    addOptionWidgetOption(m_cmbShape);
#else
    addOptionWidgetOption(m_cmbShape, m_lbShape);
#endif
    connect(m_cmbShape, SIGNAL(currentIndexChanged(int)), this, SLOT(slotSetShape(int)));

    m_lbRepeat = new QLabel(i18n("Repeat:"), widget);
    m_cmbRepeat = new KComboBox(widget);
    m_cmbRepeat->setObjectName("repeat_combo");
    m_cmbRepeat->addItem(i18nc("The gradient will not repeat", "None"));
    m_cmbRepeat->addItem(i18nc("The gradient will repeat forwards", "Forwards"));
    m_cmbRepeat->addItem(i18nc("The gradient will repeat alternatingly", "Alternating"));
    addOptionWidgetOption(m_cmbRepeat, m_lbRepeat);
    connect(m_cmbRepeat, SIGNAL(currentIndexChanged(int)), this, SLOT(slotSetRepeat(int)));


    m_lbAntiAliasThreshold = new QLabel(i18n("Anti-alias threshold:"), widget);
    m_slAntiAliasThreshold = new KisDoubleSliderSpinBox(widget);
    m_slAntiAliasThreshold->setObjectName("threshold_slider");
    m_slAntiAliasThreshold->setRange(0, 1, 3);
    m_slAntiAliasThreshold->setSingleStep(0.001);
    addOptionWidgetOption(m_slAntiAliasThreshold, m_lbAntiAliasThreshold);
    connect(m_slAntiAliasThreshold, SIGNAL(valueChanged(qreal)), this, SLOT(slotSetAntiAliasThreshold(qreal)));

    m_ckReverse = new QCheckBox(i18nc("the gradient will be drawn with the color order reversed", "Reverse"), widget);
    m_ckReverse->setObjectName("reverse_check");
    connect(m_ckReverse, SIGNAL(toggled(bool)), this, SLOT(slotSetReverse(bool)));
    addOptionWidgetOption(m_ckReverse);

    m_ckDither = new QCheckBox(i18nc("the gradient will be dithered", "Dither"), widget);
    m_ckDither->setObjectName("dither_check");
    connect(m_ckDither, SIGNAL(toggled(bool)), this, SLOT(slotSetDither(bool)));
    addOptionWidgetOption(m_ckDither);

    {
        KisCanvas2 *krimbleCanvas = dynamic_cast<KisCanvas2 *>(canvas());
        if (krimbleCanvas && krimbleCanvas->viewManager()) {
            KisCanvasResourceProvider *krimbleProvider = krimbleCanvas->viewManager()->canvasResourceProvider();
            KisGradientChooser *krimbleChooser = new KisGradientChooser(widget);
            krimbleChooser->setCanvasResourcesInterface(krimbleProvider->resourceManager()->canvasResourcesInterface());
            krimbleChooser->setEditOptionsVisible(true);
#ifdef Q_OS_ANDROID
            krimbleChooser->useTouchControls();
#endif
            m_krimblePresetChooser = krimbleChooser;
            if (krimbleProvider->currentGradient()) krimbleChooser->setCurrentResource(krimbleProvider->currentGradient());
            connect(krimbleChooser, SIGNAL(resourceSelected(KoResourceSP)), krimbleProvider, SLOT(slotGradientActivated(KoResourceSP)));
            addOptionWidgetOption(krimbleChooser);
        }
    }

    // 2026-12-06 (multi-point gradient): Apply paints the points onto the layer (one undo step), Remove Point takes
    // away the selected point, Clear takes away all of them. Enabled for the two multi-point shapes.
    {
        QWidget *krimbleButtons = new QWidget(widget);
        m_krimbleActionRow = krimbleButtons;
#ifdef Q_OS_ANDROID
        auto *krimbleButtonsLayout = new QVBoxLayout(krimbleButtons);
#else
        auto *krimbleButtonsLayout = new QHBoxLayout(krimbleButtons);
#endif
        krimbleButtonsLayout->setContentsMargins(0, 0, 0, 0);
        m_krimbleApplyButton = new QPushButton(i18n("Apply"), krimbleButtons);
        m_krimbleRemoveButton = new QPushButton(i18n("Remove Point"), krimbleButtons);
        m_krimbleClearButton = new QPushButton(i18n("Clear"), krimbleButtons);
#ifdef Q_OS_ANDROID
        for (QPushButton *button : {m_krimbleApplyButton.data(), m_krimbleRemoveButton.data(), m_krimbleClearButton.data()}) {
            button->setMinimumHeight(44);
        }
#endif
        krimbleButtonsLayout->addWidget(m_krimbleApplyButton);
        krimbleButtonsLayout->addWidget(m_krimbleRemoveButton);
        krimbleButtonsLayout->addWidget(m_krimbleClearButton);
        connect(m_krimbleApplyButton.data(), &QPushButton::clicked, this, [this]() { krimbleApply(); });
        connect(m_krimbleRemoveButton.data(), &QPushButton::clicked, this, [this]() { krimbleRemoveSelected(); });
        connect(m_krimbleClearButton.data(), &QPushButton::clicked, this, [this]() { krimbleClear(); });
        addOptionWidgetOption(krimbleButtons);
    }

    // Let the Tool Options layout recompute after font, theme or width changes.
    widget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);


    // load configuration settings into widget (updating UI will update internal variables from signals/slots)
    m_ckDither->setChecked(m_configGroup.readEntry<bool>("dither", false));
    m_ckReverse->setChecked((bool)m_configGroup.readEntry("reverse", false));
    m_cmbShape->setCurrentIndex((int)m_configGroup.readEntry("shape", 0));
    m_cmbRepeat->setCurrentIndex((int)m_configGroup.readEntry("repeat", 0));
    m_slAntiAliasThreshold->setValue((qreal)m_configGroup.readEntry("antialiasThreshold", 0.0));

    krimbleUpdateButtons();
    return widget;
}

void KisToolGradient::slotSetShape(int shape)
{
    // m_shape = static_cast<KisGradientPainter::enumGradientShape>(shape);
    // 2026-12-06 (multi-point gradient): the two multi-point entries come after Shaped and are not painter shapes
    m_krimbleShapeIndex = shape;
    if (shape <= int(KisGradientPainter::GradientShapePolygonal)) {
        m_shape = static_cast<KisGradientPainter::enumGradientShape>(shape);
    }
    m_configGroup.writeEntry("shape", shape);
    krimbleUpdateButtons();
    krimbleUpdatePoints();
}

// 2026-12-06 10:45 PM MST (George: "Do shape extras, then multi point gradient tool, ..."): the multi-point gradient
int KisToolGradient::krimbleMultiMode() const
{
    const int first = int(KisGradientPainter::GradientShapePolygonal) + 1;
    if (m_krimbleShapeIndex == first) return 1;
    if (m_krimbleShapeIndex == first + 1) return 2;
    return 0;
}

int KisToolGradient::krimblePointAt(const QPointF &imagePos) const
{
    qreal reach = 36.0;   // about a fingertip, in screen pixels
    KisCanvas2 *krimbleCanvas = dynamic_cast<KisCanvas2 *>(canvas());
    if (krimbleCanvas) reach /= qMax<qreal>(0.0001, krimbleCanvas->coordinatesConverter()->effectiveZoom());
    int best = -1;
    qreal bestD = reach;
    for (int i = 0; i < m_krimblePoints.size(); ++i) {
        const qreal d = QLineF(m_krimblePoints[i].pos, imagePos).length();
        if (d <= bestD) { bestD = d; best = i; }
    }
    return best;
}

void KisToolGradient::krimbleUpdatePoints()
{
    // the preview covers the whole image; the dots can sit past its edge, and a moved dot's old place is redrawn too
    if (canvas() && image()) {
        qreal margin = 40.0;
        KisCanvas2 *krimbleCanvas = dynamic_cast<KisCanvas2 *>(canvas());
        if (krimbleCanvas) margin /= qMax<qreal>(0.0001, krimbleCanvas->coordinatesConverter()->effectiveZoom());
        QRectF area(image()->bounds());
        for (const auto &p : m_krimblePoints) area |= QRectF(p.pos, QSizeF(1, 1));
        area.adjust(-margin, -margin, margin, margin);
        canvas()->updateCanvas(convertToPt(area | m_krimbleLastArea));
        m_krimbleLastArea = area;
    }
    krimbleUpdateButtons();
}

void KisToolGradient::krimbleUpdateButtons()
{
    const bool on = krimbleMultiMode() != 0;
    // Multi-point colours come from the canvas points, not a preset. Don't
    // show conventional gradient controls that have no effect in these modes.
    if (m_krimblePresetChooser) m_krimblePresetChooser->setVisible(!on);
    if (m_krimbleActionRow) m_krimbleActionRow->setVisible(on);
    if (m_lbRepeat) m_lbRepeat->setVisible(!on);
    if (m_cmbRepeat) m_cmbRepeat->setVisible(!on);
    if (m_lbAntiAliasThreshold) m_lbAntiAliasThreshold->setVisible(!on);
    if (m_slAntiAliasThreshold) m_slAntiAliasThreshold->setVisible(!on);
    if (m_ckReverse) m_ckReverse->setVisible(!on);
    if (m_ckDither) m_ckDither->setVisible(!on);
    if (m_krimbleApplyButton) m_krimbleApplyButton->setEnabled(on && !m_krimblePoints.isEmpty());
    if (m_krimbleRemoveButton) m_krimbleRemoveButton->setEnabled(on && m_krimbleSelected >= 0);
    if (m_krimbleClearButton) m_krimbleClearButton->setEnabled(on && !m_krimblePoints.isEmpty());
}

void KisToolGradient::krimbleRemoveSelected()
{
    if (m_krimbleSelected < 0 || m_krimbleSelected >= m_krimblePoints.size()) return;
    m_krimblePoints.remove(m_krimbleSelected);
    m_krimbleSelected = m_krimblePoints.isEmpty() ? -1 : qMin(m_krimbleSelected, m_krimblePoints.size() - 1);
    krimbleUpdatePoints();
}

void KisToolGradient::krimbleClear()
{
    m_krimblePoints.clear();
    m_krimbleSelected = -1;
    m_krimbleDragging = false;
    krimbleUpdatePoints();
}

// paints the points onto the current layer: inside the selection if there is one, with the brush opacity and
// blending mode, in one undo step
void KisToolGradient::krimbleApply()
{
    const int mode = krimbleMultiMode();
    KisImageSP image = this->image();
    KisNodeSP node = currentNode();
    if (!mode || m_krimblePoints.isEmpty() || !image || !node || !nodeEditable() || !node->paintDevice()) return;
    KisResourcesSnapshotSP resources = new KisResourcesSnapshot(image, node, canvas()->resourceManager());

    // Starting the applicator synchronously asks the active tool to end its
    // stroke. Consume the pending points first so that request cannot Apply
    // this same gradient recursively. The queued command owns its snapshot.
    const auto pts = krimbleFieldPoints(m_krimblePoints);
    krimbleClear();

    KisProcessingApplicator applicator(image, resources->currentNode(), KisProcessingApplicator::NONE,
                                       KisImageSignalVector(), kundo2_i18n("Multi-point Gradient"));
    applicator.applyCommand(
        new KisCommandUtils::LambdaCommand(
            // Dec 11, 2026: "Fix and proceed." Build 1.0.96 failed here: a captured
            // KisResourcesSnapshotSP is const inside a plain lambda, and setupPainter()
            // is not const. The lambda is now mutable.
            // [resources, pts, mode]() {
            [resources, pts, mode]() mutable {
                KisNodeSP node = resources->currentNode();
                KisPaintDeviceSP device = node->paintDevice();
                if (!device) return static_cast<KUndo2Command *>(nullptr);
                QRect area = device->defaultBounds()->bounds();
                KisSelectionSP selection = resources->activeSelection();
                if (selection) area &= selection->selectedExactRect();
                if (area.isEmpty()) return static_cast<KUndo2Command *>(nullptr);

                const KoColorSpace *rgb = KoColorSpaceRegistry::instance()->rgb8();
                KisPaintDeviceSP fill = new KisPaintDevice(rgb);
                const QVector<qreal> none;
                {
                    KisSequentialIterator it(fill, area);
                    while (it.nextPixel()) {
                        float r, g, b, a;
                        krimbleFieldColor(pts, none, mode, it.x() + 0.5, it.y() + 0.5, r, g, b, a);
                        quint8 *d = it.rawData();   // 8-bit RGBA is stored as B, G, R, A
                        d[0] = quint8(qBound(0, qRound(b * 255.0f), 255));
                        d[1] = quint8(qBound(0, qRound(g * 255.0f), 255));
                        d[2] = quint8(qBound(0, qRound(r * 255.0f), 255));
                        d[3] = quint8(qBound(0, qRound(a * 255.0f), 255));
                    }
                } // Release the writable tile iterator before reading or converting the fill.
                if (*fill->colorSpace() != *device->colorSpace()) fill->convertTo(device->colorSpace());

                KisPainter painter(device, selection);
                resources->setupPainter(&painter);
                painter.beginTransaction();
                painter.bitBlt(area.topLeft(), fill, area);
                return painter.endAndTakeTransaction();
            }));
    applicator.end();
}

void KisToolGradient::requestStrokeEnd()
{
    if (krimbleMultiMode() && !m_krimblePoints.isEmpty()) {
        krimbleApply();
        return;
    }
    KisToolPaint::requestStrokeEnd();
}

void KisToolGradient::requestStrokeCancellation()
{
    if (krimbleMultiMode() && !m_krimblePoints.isEmpty()) {
        krimbleClear();
        return;
    }
    KisToolPaint::requestStrokeCancellation();
}

void KisToolGradient::slotSetRepeat(int repeat)
{
    m_repeat = static_cast<KisGradientPainter::enumGradientRepeat>(repeat);
    m_configGroup.writeEntry("repeat", repeat);
}

void KisToolGradient::slotSetReverse(bool state)
{
    m_reverse = state;
    m_configGroup.writeEntry("reverse", state);
}

void KisToolGradient::slotSetDither(bool state)
{
    m_dither = state;
    m_configGroup.writeEntry("dither", state);
}

void KisToolGradient::slotSetAntiAliasThreshold(qreal value)
{
    m_antiAliasThreshold = value;
    m_configGroup.writeEntry("antialiasThreshold", value);
}


