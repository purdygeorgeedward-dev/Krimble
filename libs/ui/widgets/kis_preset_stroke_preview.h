// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QElapsedTimer>
#include <QImage>
#include <QObject>

#include <kis_types.h>

#include <functional>
#include <memory>
#include <optional>

class KoCanvasResourceProvider;

class KisPresetStrokePreview : public QObject
{
public:
    explicit KisPresetStrokePreview(QObject *parent);
    ~KisPresetStrokePreview() override;

    // nullopt means busy or timed out; an empty QImage means no sample can be drawn.
    using Completion = std::function<void(std::optional<QImage>)>;
    void render(KisPaintOpPresetSP preset, Completion done);

private:
    void waitForPreview(const QImage &before, QElapsedTimer timer,
                        Completion done);
    std::unique_ptr<KoCanvasResourceProvider> m_resources;
    KisImageSP m_image;
    KisPaintLayerSP m_layer;
    bool m_previousRenderTimedOut {false};
};
