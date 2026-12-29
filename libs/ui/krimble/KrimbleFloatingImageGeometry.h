#ifndef KRIMBLE_FLOATING_IMAGE_GEOMETRY_H
#define KRIMBLE_FLOATING_IMAGE_GEOMETRY_H

#include <algorithm>
#include <cmath>

namespace KrimbleFloatingImageGeometry
{
struct Size {
    int width;
    int height;
};

// Image size is measured at native physical pixels, converted into widget
// coordinates. Only shrink to fit; include the actual frame, scrollbars and
// configured zoom margin. Do not stretch the image to fill the viewport.
inline Size openingSize(double imageWidth, double imageHeight,
                        Size available, Size chrome, int margin, Size minimum)
{
    if (!std::isfinite(imageWidth) || !std::isfinite(imageHeight)
        || imageWidth <= 0 || imageHeight <= 0
        || available.width <= 0 || available.height <= 0) {
        return {0, 0};
    }

    const int padX = static_cast<int>(std::min<double>(
        available.width - 1, std::max(0, chrome.width) + 2.0 * std::max(0, margin)));
    const int padY = static_cast<int>(std::min<double>(
        available.height - 1, std::max(0, chrome.height) + 2.0 * std::max(0, margin)));
    const double scale = std::min({1.0, (available.width - padX) / imageWidth,
                                      (available.height - padY) / imageHeight});

    return {
        std::min(available.width, std::max(std::max(1, minimum.width),
            static_cast<int>(std::ceil(std::min<double>(available.width - padX, imageWidth * scale))) + padX)),
        std::min(available.height, std::max(std::max(1, minimum.height),
            static_cast<int>(std::ceil(std::min<double>(available.height - padY, imageHeight * scale))) + padY))
    };
}
}

#endif
