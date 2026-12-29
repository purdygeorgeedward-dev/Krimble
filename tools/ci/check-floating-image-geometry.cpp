#include "../../libs/ui/krimble/KrimbleFloatingImageGeometry.h"
#include <cassert>
#include <limits>
#include <iostream>

using KrimbleFloatingImageGeometry::openingSize;
using KrimbleFloatingImageGeometry::Size;

static void check(double iw, double ih, Size area, Size chrome, int margin, Size minimum, Size expected)
{
    const Size result = openingSize(iw, ih, area, chrome, margin, minimum);
    if (result.width != expected.width || result.height != expected.height) {
        std::cerr << iw << "x" << ih << ": " << result.width << "x" << result.height
                  << " expected " << expected.width << "x" << expected.height << '\n';
        std::abort();
    }
}

int main()
{
    // Small image stays small and centered at native logical dimensions plus chrome.
    check(120, 90, {360, 650}, {12, 44}, 6, {0, 0}, {144, 146});
    check(120, 90, {720, 280}, {12, 44}, 6, {0, 0}, {144, 146});
    // 1080-px image on a 3x-DPR display: 360 logical pixels, not stretched.
    check(360, 180, {768, 500}, {12, 44}, 6, {0, 0}, {384, 236});
    // Large images preserve aspect and shrink to available workspace.
    check(1000, 500, {360, 600}, {12, 44}, 6, {0, 0}, {360, 224});
    check(500, 1000, {700, 280}, {12, 44}, 6, {0, 0}, {136, 280});
    check(500, 500, {350, 280}, {12, 44}, 6, {0, 0}, {248, 280});
    // Actual title/control minimums remain readable.
    check(30, 20, {360, 650}, {12, 44}, 6, {160, 80}, {160, 80});
    check(30, 20, {100, 60}, {12, 44}, 6, {180, 100}, {100, 60});
    check(100, 100, {0, 600}, {12, 44}, 6, {0, 0}, {0, 0});
    check(0, 100, {360, 600}, {12, 44}, 6, {0, 0}, {0, 0});
    check(std::numeric_limits<double>::infinity(), 100, {360, 600}, {12, 44}, 6, {0, 0}, {0, 0});
    // Broad aspect ratio and viewport regression sweep.
    int checks = 11;
    for (int aw : {120, 320, 360, 480, 800, 1280}) {
        for (int ah : {90, 240, 360, 720, 1280}) {
            for (int iw : {1, 40, 120, 360, 800, 10000}) {
                for (int ih : {1, 40, 120, 360, 800, 10000}) {
                    const Size fit = openingSize(iw, ih, {aw, ah}, {12, 44}, 6, {0, 0});
                    assert(fit.width > 0 && fit.width <= aw);
                    assert(fit.height > 0 && fit.height <= ah);
                    assert(fit.width <= iw + 24 && fit.height <= ih + 56);
                    ++checks;
                }
            }
        }
    }
    std::cout << checks << " floating-image geometry cases passed\n";
}
