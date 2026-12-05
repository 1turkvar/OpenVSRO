#pragma once

#include <windows.h>

// One local transform / animation keyframe: a quaternion (x,y,z,w) plus a translation (28 bytes, the
// .ban keyframe record read raw). The runtime-socket ctor sets the quaternion to the identity (0,0,0,1)
// and leaves the translation uninitialised (quirk). No RTTI (plain aggregate; name ours).
struct STransform7
{
    // 0xBFC280 (index name CRTBone::Interpolate; thiscall on the transform): lerp the translation and
    // slerp the quaternion toward `other` by `t`, in place.
    void Interpolate(float t, const STransform7& other);

    float quat[4];    // +0x00
    float trans[3];   // +0x10
};
C_ASSERT(sizeof(STransform7) == 0x1C);

// 0xBFC120 (index owner D3DXQUATERNION, thiscall on the receiver): spherical interpolation of the
// receiver quaternion toward `other` by `t` along the shortest arc, in place; within 1e-6 of parallel it
// falls back to a plain lerp. The engine's own routine (acos/sin), not d3dx's D3DXQuaternionSlerp.
void QuaternionSlerp(float self[4], const float other[4], float t);
