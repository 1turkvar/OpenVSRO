#include "client/STransform7.h"
#include <math.h>   // acos / sin

// 0xBFC120
void QuaternionSlerp(float self[4], const float other[4], float t)
{
    float cosAngle = other[0] * self[0] + other[1] * self[1] + other[2] * self[2] + other[3] * self[3];
    bool flip = false;
    if (cosAngle < 0.0f)
    {
        flip = true;          // take the shorter arc: interpolate toward -other
        cosAngle = -cosAngle;
    }

    float selfWeight;
    float otherWeight;
    if (1.0f - cosAngle >= 0.000001f)
    {
        float angle = (float)acos(cosAngle);
        float invSin = 1.0f / (float)sin(angle);
        selfWeight = (float)sin((1.0f - t) * angle) * invSin;
        otherWeight = (float)sin(angle * t) * invSin;
    }
    else
    {
        otherWeight = t;      // nearly parallel: linear blend
        selfWeight = 1.0f - t;
    }
    if (flip)
        otherWeight = -otherWeight;

    self[0] = self[0] * selfWeight + other[0] * otherWeight;
    self[1] = selfWeight * self[1] + otherWeight * other[1];
    self[2] = self[2] * selfWeight + other[2] * otherWeight;
    self[3] = otherWeight * other[3] + selfWeight * self[3];
}

// 0xBFC280
void STransform7::Interpolate(float t, const STransform7& other)
{
    trans[0] = (other.trans[0] - trans[0]) * t + trans[0];
    trans[1] = (other.trans[1] - trans[1]) * t + trans[1];
    trans[2] = (other.trans[2] - trans[2]) * t + trans[2];
    QuaternionSlerp(quat, other.quat, t);
}
