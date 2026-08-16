#include "ImageData.h"

#include <algorithm>
#include <limits>

void ImageData::computeMinMax()
{
    if (pixels.empty()) {
        dataMin = 0.0f;
        dataMax = 1.0f;
        return;
    }

    float mn = std::numeric_limits<float>::max();
    float mx = std::numeric_limits<float>::lowest();
    for (float v : pixels) {
        if (!std::isfinite(v))
            continue;
        mn = std::min(mn, v);
        mx = std::max(mx, v);
    }
    if (mn > mx) {
        mn = 0.0f;
        mx = 1.0f;
    }
    dataMin = mn;
    dataMax = mx;
}
