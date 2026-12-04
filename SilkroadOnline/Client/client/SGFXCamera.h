#pragma once

#include <windows.h>
#include <stddef.h>      // offsetof
#include <d3dx9math.h>   // D3DXVECTOR3, D3DXMATRIX

// SGFXCamera: the camera record of gfxmainframe (no vtable, no RTTI; name ours). Embedded by
// CGFXMainFrame (+0x33C, the game camera every system reads through the main frame), CGFXVideo3d
// (+0x35C, copied in by ApplyCameraTransforms) and the 3D preview windows (CIFRenderStatic and
// friends construct their own with 0xBAE0A0). sizeof 0x154: CGFXMainFrame ends exactly at
// 0x33C + 0x154 = 0x490, CGFXVideo3d's next member sits at 0x35C + 0x154 = 0x4B0.
//
// Only the constructor is ported here. The pose / projection helpers (0xBAE580 rebuild matView /
// matProj from the pose, 0xBAE810, 0xBAEDE0, 0xBAEED0) and the copy operator 0x80BEB0 belong to the
// CGFXVideo3d fork (they sit in its code range and are only reached through it).
struct SGFXCamera
{
    // 0xBAE0A0: mode 2, perspective on, near 1, far 500000, field of view 60 degrees. The vectors,
    // angles and matrices are left as they are (the embedders set what they use).
    SGFXCamera();

    DWORD       dwMode;         // +0x000 camera mode (2 by default, 6 for the main frame's game camera)
    D3DXVECTOR3 vEye;           // +0x004 eye position
    D3DXVECTOR3 vLookAt;        // +0x010 focus point
    D3DXVECTOR3 vUp;            // +0x01C up vector
    D3DXVECTOR3 vDirection;     // +0x028 view direction (copied into D3DLIGHT9.Direction by the previews)
    float       fPitch;         // +0x034 (the game clamps it to >= -1.0707964)
    float       fYaw;           // +0x038
    float       fRoll;          // +0x03C
    float       fDistance;      // +0x040 eye-to-focus distance
    BYTE        bPerspective;   // +0x044 1 = perspective projection, 0 = orthographic
    float       fNear;          // +0x048
    float       fFar;           // +0x04C
    float       fFovDegrees;    // +0x050
    D3DXMATRIX  matView;        // +0x054 set as D3DTS_VIEW
    D3DXMATRIX  matProj;        // +0x094 set as D3DTS_PROJECTION
    D3DXMATRIX  matAux1;        // +0x0D4 copied by the copy operator; role not traced yet
    D3DXMATRIX  matAux2;        // +0x114 alternative view matrix of the vertex projection
};

C_ASSERT(sizeof(SGFXCamera) == 0x154);
C_ASSERT(offsetof(SGFXCamera, vEye)         == 0x004);
C_ASSERT(offsetof(SGFXCamera, vLookAt)      == 0x010);
C_ASSERT(offsetof(SGFXCamera, vUp)          == 0x01C);
C_ASSERT(offsetof(SGFXCamera, vDirection)   == 0x028);
C_ASSERT(offsetof(SGFXCamera, fPitch)       == 0x034);
C_ASSERT(offsetof(SGFXCamera, fYaw)         == 0x038);
C_ASSERT(offsetof(SGFXCamera, fRoll)        == 0x03C);
C_ASSERT(offsetof(SGFXCamera, fDistance)    == 0x040);
C_ASSERT(offsetof(SGFXCamera, bPerspective) == 0x044);
C_ASSERT(offsetof(SGFXCamera, fNear)        == 0x048);
C_ASSERT(offsetof(SGFXCamera, fFar)         == 0x04C);
C_ASSERT(offsetof(SGFXCamera, fFovDegrees)  == 0x050);
C_ASSERT(offsetof(SGFXCamera, matView)      == 0x054);
C_ASSERT(offsetof(SGFXCamera, matProj)      == 0x094);
C_ASSERT(offsetof(SGFXCamera, matAux1)      == 0x0D4);
C_ASSERT(offsetof(SGFXCamera, matAux2)      == 0x114);
