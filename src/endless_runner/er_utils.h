#ifndef ER_UTILS_H
#define ER_UTILS_H

#include <math.h>
#include <stdlib.h>

#include "endless_runner_types.h"

static inline float ErRandomFloat(float minValue, float maxValue) {
    return minValue + (maxValue - minValue) * ((float)rand() / (float)RAND_MAX);
}

static inline int ErRandomInt(int minValue, int maxValue) {
    return minValue + rand() % (maxValue - minValue + 1);
}

static inline float ErLerp(float a, float b, float t) {
    return a + (b - a) * t;
}

static inline float ErClamp(float value, float minValue, float maxValue) {
    if (value < minValue) return minValue;
    if (value > maxValue) return maxValue;
    return value;
}

static inline float ErSmoothStep(float edge0, float edge1, float value) {
    float t = ErClamp((value - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static inline float ErLaneX(int lane) {
    return (float)(lane - 1) * ER_LANE_WIDTH;
}

static inline void ErGetObstacleDimensions(int type, float* width, float* height, float* depth) {
    float w = 0.8f;
    float h = 0.8f;
    float d = 0.8f;

    switch (type) {
        case OBSTACLE_LOW_BLOCK:
            h = 0.6f;
            break;
        case OBSTACLE_HIGH_BLOCK:
            h = 1.4f;
            break;
        case OBSTACLE_FULL_BLOCK:
            w = 1.0f;
            h = 1.0f;
            d = 1.0f;
            break;
        default:
            break;
    }

    if (width) *width = w;
    if (height) *height = h;
    if (depth) *depth = d;
}

#endif // ER_UTILS_H
