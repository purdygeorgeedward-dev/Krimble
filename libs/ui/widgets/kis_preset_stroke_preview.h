// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QElapsedTimer>
#include <QImage>
#include <QObject>

#include <kis_types.h>

#include <functional>
#include <memory>

class KoCanvasResourceProvider;

class KisPresetStrokePreview : public QObject
{
public:
    explicit KisPresetStrokePreview(QObject *parent);
    ~KisPresetStrokePreview() override;

    // Finish the current request before starting another one.
    void render(KisPaintOpPresetSP preset, std::function<void(const QImage &)> done);

private:
    void waitForPreview(const QImage &before, QElapsedTimer timer,
                        std::function<void(const QImage &)> done);
    std::unique_ptr<KoCanvasResourceProvider> m_resources;
    KisImageSP m_image;
    KisPaintLayerSP m_layer;
    bool m_previousRenderTimedOut {false};
};
