#pragma once
#include <cmath>

inline float VitesseSeuillee(float manche, float zone, float vmax) {
    if (std::fabs(manche) < zone) {
        return 0.0f;
    }
    return manche * vmax;
}

inline float VitesseRetiree(float manche, float zone, float vmax) {
    const float absolue = std::fabs(manche);
    if (absolue < zone) {
        return 0.0f;
    }
    const float reste = (absolue - zone) / (1.0f - zone);
    return std::copysign(reste, manche) * vmax + 0.0f;
}
