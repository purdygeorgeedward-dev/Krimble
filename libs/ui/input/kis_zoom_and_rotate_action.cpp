/*
 * This file is part of the KDE project
 * SPDX-FileCopyrightText: 2019 Sharaf Zaman <sharafzaz121@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include <QApplication>
#include <QTouchEvent>

#include <klocalizedstring.h>
#include <kis_canvas_controller.h>
#include <kis_canvas2.h>
#include <KisViewManager.h>
#include <kis_algebra_2d.h>

#include "kis_zoom_and_rotate_action.h"
#include "kis_input_manager.h"
#include <KoViewTransformStillPoint.h>
#include <KisUsageLogger.h>   // KRIMBLE 2026-11-30 (George: "Ok. Do that."): KRIMBLE-VIEW lines in Show Krimble Log, to catch the blurry, turned image on open
#include <kis_coordinates_converter.h>
#include <kis_image.h>
#ifdef Q_OS_ANDROID
#include <KoToolManager.h>
#include <brushengine/kis_paintop_preset.h>
#include <kis_canvas_resource_provider.h>
#include <kis_image_config.h>
#endif

static void krimbleLogPinch(const QString &where, KisCanvas2 *canvas)
{
    if (!canvas || !canvas->coordinatesConverter()) return;
    const KisCoordinatesConverter *c = canvas->coordinatesConverter();
    const QWidget *cw = canvas->canvasWidget();
    KisImageSP image = canvas->image().toStrongRef();
    KisUsageLogger::log(QStringLiteral("KRIMBLE-VIEW %1 | canvas widget %2 x %3 | zoom %4% mode %5 effective %6 | rotation %7 | mirror x %8 y %9 | detail level %10")
            .arg(where).arg(cw ? cw->width() : -1).arg(cw ? cw->height() : -1)
            .arg(c->zoomInPercent()).arg(int(c->zoomMode())).arg(c->effectiveZoom())
            .arg(c->rotationAngle()).arg(c->xAxisMirrored() ? 1 : 0).arg(c->yAxisMirrored() ? 1 : 0)
            .arg(image ? image->currentLevelOfDetail() : -1));
}

class KisZoomAndRotateAction::Private {
public:
    Private() {}

    int shortcutIndex {0};
    QPointF lastPosition {0, 0};
    float lastDistance {0.0};
    qreal previousAngle {0.0};
    qreal initialReferenceAngle {0.0};
    qreal accumRotationAngle {0.0};

#ifdef Q_OS_ANDROID
    KisPaintOpPresetSP brushPreset;
    qreal initialBrushSize {0.0};
    qreal initialBrushDistance {0.0};
#endif
    KoViewTransformStillPoint actionStillPoint;
};

KisZoomAndRotateAction::KisZoomAndRotateAction()
    : KisAbstractInputAction ("Zoom and Rotate Canvas")
    , d(new Private)
{
    setName(i18n("Zoom and Rotate Canvas"));
    QHash<QString, int> shortcuts;
    shortcuts.insert(i18n("Rotate Mode"), ContinuousRotateMode);
    shortcuts.insert(i18n("Discrete Rotate Mode"), DiscreteRotateMode);
    setShortcutIndexes(shortcuts);
}

KisZoomAndRotateAction::~KisZoomAndRotateAction()
{
}

int KisZoomAndRotateAction::priority() const
{
    return 5;
}

void KisZoomAndRotateAction::activate(int shortcut)
{
    Q_UNUSED(shortcut);
}

void KisZoomAndRotateAction::deactivate(int shortcut)
{
    Q_UNUSED(shortcut);
}

void KisZoomAndRotateAction::begin(int shortcut, QEvent *event)
{
#ifdef Q_OS_ANDROID
    d->brushPreset.clear();
    d->initialBrushDistance = 0.0;
#endif
    QTouchEvent *touchEvent = dynamic_cast<QTouchEvent *>(event);

    if (touchEvent && touchEvent->touchPoints().size() > 0) {
#ifdef Q_OS_ANDROID
        if (qApp->property("krimblePinchBrushSize").toBool()
            && KoToolManager::instance()->activeToolId() == QLatin1String("KritaShape/KisToolBrush")) {
            KisCanvas2 *canvas = inputManager()->canvas();
            KisViewManager *view = canvas ? canvas->viewManager() : nullptr;
            KisCanvasResourceProvider *resources = view ? view->canvasResourceProvider() : nullptr;
            if (resources && resources->size() > 0.0) {
                d->brushPreset = resources->currentPreset();
                d->initialBrushSize = resources->size();
                if (d->brushPreset) return;
            }
        }
#endif
        d->shortcutIndex = shortcut;
        d->lastPosition = touchEvent->touchPoints().at(0).pos();
        d->lastDistance = 0;
        d->previousAngle = 0;
        d->initialReferenceAngle = 0;
        d->accumRotationAngle = 0;
        krimbleLogPinch(QStringLiteral("pinch start"), inputManager()->canvas());   // KRIMBLE 2026-11-30 (George: "Ok. Do that."): KRIMBLE-VIEW lines in Show Krimble Log, to catch the blurry, turned image on open
        d->actionStillPoint = inputManager()->canvas()->coordinatesConverter()->makeWidgetStillPoint(d->lastPosition);
    }
}

void KisZoomAndRotateAction::cursorMovedAbsolute(const QPointF &, const QPointF &)
{
}

void KisZoomAndRotateAction::end(QEvent *event)
{
#ifdef Q_OS_ANDROID
    d->brushPreset.clear();
#endif
    KisAbstractInputAction::end(event);
}

qreal angleForSnapping(qreal angle)
{
    if (angle < 0) {
        return std::fmod(angle - 2, 45) + 2;
    } else {
        return std::fmod(angle + 2, 45) - 2;
    }
}

void KisZoomAndRotateAction::inputEvent(QEvent *event)
{
    switch (event->type()) {
    case QEvent::TouchUpdate: {
        QTouchEvent *tevent = dynamic_cast<QTouchEvent *>(event);
#ifdef Q_OS_ANDROID
        if (d->brushPreset && tevent) {
            const auto points = tevent->touchPoints();
            if (points.size() != 2 || (tevent->touchPointStates() & Qt::TouchPointReleased)) {
                d->initialBrushDistance = 0.0;
                return;
            }

            KisCanvas2 *canvas = inputManager()->canvas();
            KisViewManager *view = canvas ? canvas->viewManager() : nullptr;
            KisCanvasResourceProvider *resources = view ? view->canvasResourceProvider() : nullptr;
            if (!resources || resources->currentPreset() != d->brushPreset) return;

            const qreal distance = QLineF(points[0].pos(), points[1].pos()).length();
            if (distance < 10.0) return;
            if (d->initialBrushDistance == 0.0) {
                d->initialBrushDistance = distance;
                d->initialBrushSize = resources->size();
                return;
            }
            const qreal maxSize = KisImageConfig(true).maxBrushSize();
            resources->setSize(qBound<qreal>(0.01, d->initialBrushSize * distance / d->initialBrushDistance, maxSize));
            return;
        }
#endif
        if (tevent && tevent->touchPoints().size() > 1) {

            const QPointF p0 = tevent->touchPoints().at(0).pos();
            const QPointF p1 = tevent->touchPoints().at(1).pos();

            const qreal rotationAngle = canvasRotationAngle(p0, p1);
            const float dist = QLineF(p0, p1).length();
            const float scaleDelta = qFuzzyCompare(1.0f, 1.0f + d->lastDistance) ? 1.f : dist / d->lastDistance;

            KisCanvas2 *canvas = inputManager()->canvas();
            KisCanvasController *controller = static_cast<KisCanvasController *>(canvas->canvasController());
            const qreal newZoom = canvas->viewConverter()->zoom() * scaleDelta;
            KoViewTransformStillPoint adjustedStillPoint = d->actionStillPoint;
            adjustedStillPoint.second = p0;
            const bool krimbleFirstStep = qFuzzyCompare(1.0f, 1.0f + d->lastDistance);   // KRIMBLE 2026-11-30 (George: "Ok. Do that."): KRIMBLE-VIEW lines in Show Krimble Log, to catch the blurry, turned image on open
            controller->setZoom(KoZoomMode::ZOOM_CONSTANT, newZoom, adjustedStillPoint);
            if (krimbleFirstStep) krimbleLogPinch(QStringLiteral("pinch first step"), canvas);
            
            // Rotation removed from default pinch gesture - see wishlist #9.
// controller->rotateCanvas(rotationAngle, adjustedStillPoint);
            
            d->lastPosition = p0;
            d->lastDistance = dist;

            return;
        }
    }
    default:
        break;
    }
    KisAbstractInputAction::inputEvent(event);
}

KisInputActionGroup KisZoomAndRotateAction::inputActionGroup(int shortcut) const
{
    Q_UNUSED(shortcut);
    return ViewTransformActionGroup;
}

qreal KisZoomAndRotateAction::canvasRotationAngle(QPointF p0, QPointF p1)
{
    const QPointF slope = p1 - p0;
    const qreal currentAngle = std::atan2(slope.y(), slope.x());

    switch (d->shortcutIndex) {
    case ContinuousRotateMode: {
        if (!d->previousAngle) {
            d->previousAngle = currentAngle;
            return 0;
        }
        qreal rotationAngle = (180 / M_PI) * (currentAngle - d->previousAngle);
        d->previousAngle = currentAngle;

        KisCanvas2 *canvas = inputManager()->canvas();
        KisCanvasController *controller = static_cast<KisCanvasController *>(canvas->canvasController());
        const qreal canvasAnglePostRotation = controller->rotation() + rotationAngle;
        const qreal snapDelta = angleForSnapping(canvasAnglePostRotation);
        // we snap the canvas to an angle that is a multiple of 45
        if (abs(snapDelta) <= 2 && abs(d->accumRotationAngle) <= 2) {
            // accumulate the relative angle of finger from the point when we started snapping
            d->accumRotationAngle += rotationAngle;
            rotationAngle = rotationAngle - snapDelta;
        } else {
            // snap the canvas out using the accumulated angle
            rotationAngle += d->accumRotationAngle;
            d->accumRotationAngle = 0;
        }

        return rotationAngle;
    }
    case DiscreteRotateMode: {
        if (!d->initialReferenceAngle) {
            d->initialReferenceAngle = currentAngle;
            return 0;
        }
        qreal rotationAngle = 0;
        const qreal relativeAngle = (180 / M_PI) * (currentAngle - d->initialReferenceAngle);
        const qreal rotationThreshold = 15;

        // if the canvas is moved in either direction with an angle greater than the threshold, we rotate the canvas in
        // that direction by 15°.
        if (std::abs(relativeAngle) >= rotationThreshold && std::abs(relativeAngle) <= (360 - rotationThreshold)) {
            // set reference as currentAngle to check if we go beyond the threshold next time
            d->initialReferenceAngle = currentAngle;

            if (std::abs(relativeAngle) <= 180) {
                rotationAngle = KisAlgebra2D::copysign(15.0, relativeAngle);
            } else {
                // if we're over 180, it means the canvas has to be rotated in the opposite direction of the current
                // angle. E.g if the relative angle is +341° then we move the canvas by -15° (because the actual effect
                // is 341 - 360 = -19°  on the original theta).
                rotationAngle = KisAlgebra2D::copysign(15.0, -relativeAngle);
            }
        }
        return rotationAngle;
    }
    default:
        qWarning() << "KisZoomAndRotateAction: Unrecognized shortcut" << d->shortcutIndex;
        return 0;
    }
}
