// SPDX-License-Identifier: GPL-2.0-or-later
// Standalone test (run from plugins/tools/tool_smart_patch):
// c++ -std=c++17 -O2 -pthread krimble_inpaint.cpp tests/krimble_inpaint_regression.cpp -o /tmp/krimble-inpaint-test
// /tmp/krimble-inpaint-test
#include "../krimble_inpaint.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <vector>

namespace {
constexpr int W = 48, H = 48, C = 4;
using Pixels = std::vector<uint8_t>;
using Engine = bool (*)(uint8_t *, const uint8_t *, int, int, int, const KrimbleInpaint::Options &, uint8_t *);

void require(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

Pixels fixture()
{
    Pixels pixels(W * H * C);
    for (int i = 0; i < W * H; ++i) {
        pixels[i * C] = 70;
        pixels[i * C + 1] = 110;
        pixels[i * C + 2] = 160;
        pixels[i * C + 3] = 255;
    }
    return pixels;
}

Pixels mask()
{
    Pixels hole(W * H, 0);
    for (int y = 20; y < 27; ++y)
        for (int x = 20; x < 27; ++x)
            hole[y * W + x] = 1;
    return hole;
}

Pixels damaged(const Pixels &hole)
{
    Pixels image = fixture();
    for (int i = 0; i < W * H; ++i)
        if (hole[i])
            std::fill_n(image.begin() + i * C, 3, uint8_t(240));
    return image;
}

void testEngine(Engine engine, int radius, int threads)
{
    const Pixels hole = mask();
    const Pixels before = damaged(hole);
    Pixels image = before, filled(W * H, 0);
    KrimbleInpaint::Options options;
    options.patchRadius = radius;
    options.threads = threads;
    options.expand = 0;
    require(engine(image.data(), hole.data(), W, H, C, options, filled.data()), "valid fill");
    bool changed = false;
    for (int i = 0; i < W * H; ++i) {
        require(bool(filled[i]) == bool(hole[i]), "reported coverage");
        if (!hole[i]) {
            require(std::equal(image.begin() + i * C, image.begin() + (i + 1) * C, before.begin() + i * C), "known pixels unchanged");
        } else {
            changed |= image[i * C] != before[i * C];
            require(image[i * C + 3] == 255, "opaque alpha preserved");
        }
    }
    require(changed, "damaged area reconstructed");

    image = before;
    options.progress = [](float) { return false; };
    require(!engine(image.data(), hole.data(), W, H, C, options, nullptr), "cancellation result");
    require(image == before, "cancelled fill leaves pixels unchanged");

    options.progress = {};
    Pixels full(W * H, 1);
    require(!engine(image.data(), full.data(), W, H, C, options, nullptr), "full selection rejected");
    require(image == before, "full selection leaves pixels unchanged");
    full[0] = 0;
    require(!engine(image.data(), full.data(), W, H, C, options, nullptr), "no usable source patch rejected");
    require(image == before, "no-source failure leaves pixels unchanged");
}

void testSeamCancellation()
{
    const Pixels hole = mask(), before = damaged(hole);
    Pixels image = before;
    KrimbleInpaint::Options options;
    options.threads = 2;
    options.expand = 0;
    bool enteredSeam = false;
    options.progress = [&](float progress) {
        if (progress > 0.91f) {
            enteredSeam = true;
            return false;
        }
        return true;
    };
    require(!KrimbleInpaint::inpaint(image.data(), hole.data(), W, H, C, options, nullptr), "seam cancellation");
    require(enteredSeam, "seam progress reported");
    require(image == before, "seam cancellation leaves pixels unchanged");
}
}

int main()
{
    testEngine(KrimbleInpaint::inpaint, 3, 1);
    testEngine(KrimbleInpaint::inpaintLegacy, 3, 2);
    testSeamCancellation();
    // A second simultaneous fill with a different radius must not invalidate
    // the first fill's transform table or share its mutable data.
    std::thread a([] { testEngine(KrimbleInpaint::inpaint, 2, 2); });
    std::thread b([] { testEngine(KrimbleInpaint::inpaint, 5, 2); });
    a.join();
    b.join();
    std::cout << "Krimble inpainting regression tests passed\n";
}
