// SPDX-License-Identifier: GPL-2.0-or-later
// Krimble 2026-10-19: moved here from content_aware_fill_plugin.cpp (krimbleContentAwareFill, 2026-10-18 and 19) so that the healing brush can use it too,
// with a choice of method (George: "Make the different types options in the tool options panel.").
#include "krimble_fill.h"
#include "krimble_inpaint.h"

#include <KSharedConfig>
#include <KConfigGroup>
#include <kis_paint_device.h>
#include <kis_selection.h>
#include <kis_image_config.h>
#include <kis_memory_statistics_server.h>
#include <QFile>
#include <kis_pixel_selection.h>
#include <KoColorSpace.h>
#include <KoColorSpaceRegistry.h>
#include <KoMixColorsOp.h>
#include <kis_iterator_ng.h>
#include <QImage>
#include <QMutex>
#include <vector>
#include <cstring>
#include <new>

namespace KrimbleFill {

int savedMethod()
{
    const int m = KSharedConfig::openConfig()->group("KrimbleContentAwareFill").readEntry("method", int(Sharp));
    return (m >= Sharp && m <= Classic) ? m : int(Sharp);
}

void saveMethod(int method)
{
    KConfigGroup group = KSharedConfig::openConfig()->group("KrimbleContentAwareFill");
    group.writeEntry("method", method);
    group.sync();
}

static QString s_lastStatus;
static QMutex s_statusMutex;
static bool say(const QString &status)
{
    QMutexLocker lock(&s_statusMutex);
    s_lastStatus = status;
    return false;
}

QString lastStatus()
{
    QMutexLocker lock(&s_statusMutex);
    return s_lastStatus;
}

// Conservative working-set estimates include the pyramids, match arrays and seam buffers.
// The budget is not a guarantee of physical RAM; keep a ceiling even on large devices.
static qint64 pixelBudget(int method)
{
    const qint64 mib = 1024 * 1024;
    const auto stats = KisMemoryStatisticsServer::instance()->fetchMemoryStatistics(KisImageSP());
    const qint64 configured = qint64(KisImageConfig(true).tilesHardLimit()) * mib;
    const qint64 headroom = qMax<qint64>(0, configured - stats.realMemorySize);
    qint64 bytes = qMin(configured / 3, headroom / 2);
#ifdef Q_OS_LINUX
    QFile meminfo(QStringLiteral("/proc/meminfo"));
    if (meminfo.open(QIODevice::ReadOnly)) {
        while (!meminfo.atEnd()) {
            const QByteArray line = meminfo.readLine();
            if (line.startsWith("MemAvailable:")) {
                bool ok = false;
                const qint64 kb = line.mid(13).simplified().split(' ').value(0).toLongLong(&ok);
                if (ok && kb > 0) bytes = qMin(bytes, kb * 1024 / 4);
                break;
            }
        }
    }
#endif
    const qint64 bytesPerPixel = method == Smooth ? 256 : 128;
    return qBound<qint64>(0, bytes / bytesPerPixel, method == Smooth ? 4000000 : 8000000);
}

bool fill(KisPaintDeviceSP imageDev, KisPaintDeviceSP maskDev, const QRect &bounds, int method, int patchRadius, int accuracy, KisSelectionSP selection, const std::function<bool(float)> &progress)
try {
    if (!imageDev || !maskDev) return say(QStringLiteral("no image or mask"));
    if (progress && !progress(0.0f)) return say(QStringLiteral("cancelled"));
    if (method != Sharp && method != Smooth) return say(QStringLiteral("Classic method chosen"));
    QRect maskRect = maskDev->exactBounds() & bounds;
    if (selection) maskRect = maskRect.intersected(selection->projection()->exactBounds());
    if (maskRect.isEmpty()) return say(QStringLiteral("nothing selected"));
    const int holeShort = qMin(maskRect.width(), maskRect.height());
    const qint64 budget = pixelBudget(method);
    if (budget < 24 * 24) return say(QStringLiteral("not enough available memory"));
    // Accuracy controls the surrounding source search, just as in Classic.
    const int quality = qBound(0, accuracy, 100);
    int margin = qMax(64, int((1.0 + quality / 50.0) * holeShort) + 24);
    QRect roi = maskRect.adjusted(-margin, -margin, margin, margin) & bounds;
    while (margin > 16 && qint64(roi.width()) * roi.height() > budget) {
        margin = margin * 3 / 4;
        roi = maskRect.adjusted(-margin, -margin, margin, margin) & bounds;
    }
    if (roi.width() < 24 || roi.height() < 24) return say(QStringLiteral("area too small"));
    if (qint64(roi.width()) * roi.height() > budget) return say(QStringLiteral("area too big"));

    const int w = roi.width(), h = roi.height();
    const KoColorSpace *rgb8 = KoColorSpaceRegistry::instance()->rgb8();
    QImage img = imageDev->convertToQImage(rgb8->profile(), roi.x(), roi.y(), w, h).convertToFormat(QImage::Format_ARGB32);
    if (img.isNull()) return say(QStringLiteral("picture could not be read"));

    std::vector<uint8_t> pixels(size_t(w) * h * 4);
    for (int y = 0; y < h; ++y) std::memcpy(&pixels[size_t(y) * w * 4], img.constScanLine(y), size_t(w) * 4);

    std::vector<uint8_t> maskBytes(size_t(w) * h);
    maskDev->readBytes(maskBytes.data(), roi);                            // the selection is an 8-bit alpha device: one byte per pixel
    if (selection) {
        std::vector<uint8_t> selectionBytes(maskBytes.size());
        selection->projection()->readBytes(selectionBytes.data(), roi);
        for (size_t i = 0; i < maskBytes.size(); ++i) {
            maskBytes[i] = uint8_t((unsigned(maskBytes[i]) * selectionBytes[i] + 127) / 255);
        }
    }
    std::vector<uint8_t> hole(size_t(w) * h);
    size_t holeCount = 0;
    for (size_t i = 0; i < hole.size(); ++i) { hole[i] = maskBytes[i] != 0 ? 1 : 0; holeCount += hole[i]; }
    if (holeCount == 0) return say(QStringLiteral("nothing selected"));

    std::vector<uint8_t> filled(size_t(w) * h, 0);
    KrimbleInpaint::Options options;
    options.patchRadius = qBound(2, patchRadius, method == Sharp ? 5 : 8);
    bool cancelled = false;
    if (progress) options.progress = [&](float value) {
        if (!progress(value * 0.95f)) cancelled = true;
        return !cancelled;
    };
    bool ok = false;
    try {
        ok = (method == Smooth)
            ? KrimbleInpaint::inpaintLegacy(pixels.data(), hole.data(), w, h, 4, options, filled.data())
            : KrimbleInpaint::inpaint(pixels.data(), hole.data(), w, h, 4, options, filled.data());
    } catch (const std::bad_alloc &) {
        ok = false;
        return say(QStringLiteral("out of memory"));
    }
    if (cancelled) return say(QStringLiteral("cancelled"));
    if (!ok) return say(QStringLiteral("engine could not fill"));
    size_t filledCount = 0;
    for (uint8_t v : filled) filledCount += v ? 1 : 0;
    if (filledCount == 0) return say(QStringLiteral("nothing filled"));

    // the result, in the colour space of the layer, and only the replaced pixels copied
    QImage out(w, h, QImage::Format_ARGB32);
    if (out.isNull()) return say(QStringLiteral("out of memory"));
    for (int y = 0; y < h; ++y) std::memcpy(out.scanLine(y), &pixels[size_t(y) * w * 4], size_t(w) * 4);
    KisPaintDeviceSP result = new KisPaintDevice(imageDev->colorSpace());
    result->convertFromQImage(out, rgb8->profile(), roi.x(), roi.y());
    const int pixelSize = imageDev->pixelSize();
    std::vector<quint8> mixed(size_t(pixelSize), 0);
    const KoMixColorsOp *mix = imageDev->colorSpace()->mixColorsOp();
    // Last cancellation checkpoint before touching the original paint device.
    if (progress && !progress(1.0f)) return say(QStringLiteral("cancelled"));
    for (int y = 0; y < h; ++y) {
        KisHLineIteratorSP dst = imageDev->createHLineIteratorNG(roi.x(), roi.y() + y, w);
        KisHLineConstIteratorSP src = result->createHLineConstIteratorNG(roi.x(), roi.y() + y, w);
        int x = 0;
        do {
            const size_t i = size_t(y) * w + x;
            // The engine expands the working mask to find clean context, but the
            // writeback must honor the user's original soft selection exactly.
            if (filled[i] && maskBytes[i]) {
                if (maskBytes[i] == 255) {
                    std::memcpy(dst->rawData(), src->rawDataConst(), size_t(pixelSize));
                } else {
                    const quint8 *colors[] = {dst->rawData(), src->rawDataConst()};
                    const qint16 weights[] = {qint16(255 - maskBytes[i]), qint16(maskBytes[i])};
                    mix->mixColors(colors, weights, 2, mixed.data());
                    std::memcpy(dst->rawData(), mixed.data(), size_t(pixelSize));
                }
            }
            ++x;
        } while (dst->nextPixel() && src->nextPixel());
    }
    {
        QMutexLocker lock(&s_statusMutex);
        s_lastStatus = (method == Smooth) ? QStringLiteral("Smooth engine") : QStringLiteral("Sharp engine");
    }
    return true;
} catch (const std::bad_alloc &) {
    return say(QStringLiteral("out of memory"));
}

}
