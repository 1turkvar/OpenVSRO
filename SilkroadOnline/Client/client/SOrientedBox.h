#pragma once

#include <d3dx9math.h>   // D3DXVECTOR3

// SOrientedBox - the argument of IFrustum::IntersectsOrientedBox. A leading AABB (min.xyz, max.xyz)
// followed by the eight world-space corners of an oriented shape. Only the eight corners are read by
// the frustum test; the leading AABB is carried for the caller's own use. The total extent past the
// last read float (corner[7].z) is unproven, so no sizeof is asserted.
struct SOrientedBox
{
    float       aabb[6];     // +0x00 min.xyz, max.xyz (not read by the frustum OBB test)
    D3DXVECTOR3 corners[8];  // +0x18 eight world-space corners
};

C_ASSERT(offsetof(SOrientedBox, corners) == 0x18);
