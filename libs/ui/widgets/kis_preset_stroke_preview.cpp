// SPDX-License-Identifier: GPL-2.0-or-later
#include "kis_preset_stroke_preview.h"

#include <QElapsedTimer>
#include <QLinearGradient>
#include <QPainter>
#include <QTimer>

#include <utility>
#include <QVariant>

#include <KoCanvasResourceProvider.h>
#include <KoColorSpaceRegistry.h>
#include <KoCompositeOpRegistry.h>
#include <KoStopGradient.h>
#include <brushengine/kis_paintop_preset.h>
#include <brushengine/kis_paintop_registry.h>
#include <brushengine/kis_paintop_settings.h>
#include <kis_image.h>
#include <kis_paint_layer.h>

#include "KisAsynchronousStrokeUpdateHelper.h"
#include "strokes/KisFreehandStrokeInfo.h"
#include "strokes/freehand_stroke.h"

KisPresetStrokePreview::KisPresetStrokePreview(QObject *parent)
    : QObject(parent)
{
}

KisPresetStrokePreview::~KisPresetStrokePreview()
{
    if (m_image) m_image->waitForDone();
}

void KisPresetStrokePreview::render(KisPaintOpPresetSP preset, std::function<void(const QImage &)> done)
{
    if (!preset || !preset->valid() || !preset->settings()) {
        done(QImage());
        return;
    }
    const QString engine = preset->paintOp().id();
    if (engine == QLatin1String("duplicate") || !KisPaintOpRegistry::instance()->contains(engine)) {
        done(QImage());
        return;
    }

    const KoColorSpace *colorSpace = KoColorSpaceRegistry::instance()->rgb8();
    if (!m_image) {
        m_image = new KisImage(nullptr, 160, 72, colorSpace, QStringLiteral("Preset stroke preview"));
        m_layer = new KisPaintLayer(m_image, QStringLiteral("Sample stroke"), OPACITY_OPAQUE_U8, colorSpace);
        m_resources = std::make_unique<KoCanvasResourceProvider>();
    }

    // An earlier render may still be finishing after the preview timed out.
    if (m_previousRenderTimedOut && !m_image->isIdle()) {
        done(QImage());
        return;
    }
    m_previousRenderTimedOut = false;

    const auto previewPreset = preset->clone().dynamicCast<KisPaintOpPreset>();
    auto settings = previewPreset->settings();
    // Keep tiny pens distinguishable and bound the working size of large, textured brushes.
    settings->setPaintOpSize(qBound<qreal>(4.0, settings->paintOpSize(), 30.0));
    const QString composite = settings->effectivePaintOpCompositeOp();
    const QColor ink(28, 33, 44);

    KisPaintDeviceSP device = m_layer->paintDevice();
    device->clear();
    const QRect bounds = m_image->bounds();
    if ((!composite.isEmpty() && composite != COMPOSITE_OVER)
        || engine == QLatin1String("colorsmudge") || engine == QLatin1String("deformbrush")
        || engine == QLatin1String("filter")) {
        // Erasers, smudgers and effect brushes need existing paint to show what they change.
        QImage backing(bounds.size(), QImage::Format_ARGB32);
        backing.fill(Qt::transparent);
        {
            QPainter painter(&backing);
            for (int x = 0; x < backing.width(); x += 10) {
                const QColor color = (x / 10) % 2 ? QColor(104, 118, 133) : QColor(173, 186, 196);
                painter.fillRect(x, 13, 10, backing.height() - 26, color);
            }
        }
        device->convertFromQImage(backing, nullptr);
    }
    const QImage before = device->convertToQImage(nullptr, bounds);

    m_resources->setForegroundColor(KoColor(ink, colorSpace));
    m_resources->setResource(KoCanvasResource::CurrentEffectiveCompositeOp,
                             composite.isEmpty() ? COMPOSITE_OVER : composite);
    if (previewPreset->requiredCanvasResources().contains(KoCanvasResource::CurrentGradient)) {
        QLinearGradient inkGradient;
        inkGradient.setColorAt(0, ink);
        inkGradient.setColorAt(1, QColor(157, 173, 198));
        const KoAbstractGradientSP gradient = KoStopGradient::fromQGradient(&inkGradient);
        m_resources->setResource(KoCanvasResource::CurrentGradient, QVariant::fromValue(gradient));
    }
    KisResourcesSnapshotSP resources = new KisResourcesSnapshot(m_image, m_layer, m_resources.get(),
                                                               nullptr, {}, previewPreset);
    resources->setOpacity(settings->paintOpOpacity());
    resources->setFGColorOverride(KoColor(ink, colorSpace));
    resources->setMirroring(false, false);

    auto *stroke = new FreehandStrokeStrategy(resources, new KisFreehandStrokeInfo,
                                               kundo2_noi18n("Preset stroke preview"));
    const KisStrokeId strokeId = m_image->startStroke(stroke);
    KisPaintInformation start(QPointF(20, 51), 0.20);
    KisPaintInformation middle(QPointF(79, 33), 1.0);
    KisPaintInformation end(QPointF(140, 34), 0.28);
    middle.setCurrentTime(260);
    end.setCurrentTime(540);
    m_image->addJob(strokeId, new FreehandStrokeStrategy::Data(0, start, QPointF(45, 49),
                                                              QPointF(52, 21), middle));
    m_image->addJob(strokeId, new FreehandStrokeStrategy::Data(0, middle, QPointF(100, 43),
                                                              QPointF(116, 51), end));
    m_image->addJob(strokeId, new KisAsynchronousStrokeUpdateHelper::UpdateData(true));
    m_image->endStroke(strokeId);

    // In Wash mode the brush first paints to a temporary device, then merges
    // it into the layer in follow-up jobs. Read the layer only once all work
    // has finished, without blocking the UI or the user's canvas.
    QElapsedTimer timer;
    timer.start();
    waitForPreview(before, timer, std::move(done));
}

void KisPresetStrokePreview::waitForPreview(const QImage &before, QElapsedTimer timer,
                                           std::function<void(const QImage &)> done)
{
    if (m_image->isIdle()) {
        const QImage result = m_layer->paintDevice()->convertToQImage(nullptr, m_image->bounds());
        done(result == before ? QImage() : result);
    } else if (timer.hasExpired(5000)) {
        m_previousRenderTimedOut = true;
        done(QImage());
    } else {
        QTimer::singleShot(24, this, [this, before, timer, done = std::move(done)]() mutable {
            waitForPreview(before, timer, std::move(done));
        });
    }
}
