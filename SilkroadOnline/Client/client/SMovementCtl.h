#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3
#include "SNavPosition.h"

class CICharactor;
class CMsgStreamBuffer;

// SMovementCtl (0xC0, no RTTI; name ours): the movement controller of a character. It is a member of
// CICharactor at +0x668 (constructed by 0x9E0CD0 inside CICharactor's ctor, bound to its owner by
// Initialize 0x9DFFD0), not a member of CIGIDObject. The global 0xEEF5F0 is not this struct: it is
// the owner pointer that SetActive publishes for the locally controlled character (FR19's
// "EEF5F0+0x668" is that character's controller). Sibling of the CNavigationDeadreckon logic; turn
// speed 3*PI rad/s.
//
// The movement bodies (StepMovement 0x9E0E60, ApplyMovementPacket 0x9E0D50, BeginMoveToPosition
// 0x9E0550, BeginMoveWithHeading 0x9E08A0, ValidateDestinationDistance 0x9E1050, TurnTowards
// 0x9E02F0, AdvanceMovement 0x9E0960, ...) are a follow-up port of this struct; CICharactor calls them
// through the declarations below.
struct SMovementCtl
{
    // 0x9E0CD0: zero the three position blocks, the rotation state and the flags; speed scale 1.0.
    SMovementCtl();

    // 0x9DFFD0: bind to the owner and clear the run flag, mode, turn flags, pending action and the
    // moving flag. Returns 0.
    int Initialize(CICharactor* pOwner);
    // 0x9E0000: mark the controller as the locally driven one; when set, publish the owner as the
    // local mover (0xEEF5F0).
    void SetActive(int bActive);
    // 0x9E00C0 (inlined by most callers; `retn 10h`): store the speed of the motion (0 walk, 1 run).
    // The two trailing arguments are not read.
    void SetSpeed(int nMotion, float fSpeed, float fUnused1, float fUnused2) { afSpeed[nMotion] = fSpeed; }
    // 0x9E00D0: stop: clear the moving flag, the pending action and the mode. Returns 0.
    int ClearMovementState();

    // --- follow-up bodies (see the header note) ---
    // 0x9E0E60: advance the movement by one frame.
    void StepMovement();
    // 0x9E0D50: apply a position record (snap to it and stop).
    void ApplyMovementPacket(const SNavPosition* pPos);
    // 0x9E0550: start moving to vDest in region wRegion.
    void BeginMoveToPosition(WORD wRegion, const D3DXVECTOR3* pDest);
    // 0x9E08A0: start moving from pPos (region wRegion) along the heading fAngle.
    void BeginMoveWithHeading(WORD wRegion, const D3DXVECTOR3* pPos, float fAngle);
    // 0x9E1050: 1 when the destination is within 50 units of the owner; otherwise snap the owner to
    // the destination (ApplyMovementPacket) and 0.
    int ValidateDestinationDistance();

    CICharactor*  pOwner;            // +0x00 Initialize
    float         afSpeed[2];        // +0x04 walk / run speed (SetSpeed)
    DWORD         bLocalControl;     // +0x0C SetActive
    DWORD         bRun;              // +0x10 0 walk, 1 run (CICharactor::ApplySpawnPosition copies SICharInfo's run flag)
    SNavPosition  curPos;            // +0x14 current position
    SNavPosition  startPos;          // +0x30 position the current move started from
    SNavPosition  destPos;           // +0x4C destination (its fAngle is the target heading)
    DWORD         adwRotation[3];    // +0x68 rotation state
    DWORD         adwTargetRot[3];   // +0x74 target rotation
    BYTE          byMode;            // +0x80 1 move to a position, 2 move along a heading
    BYTE          abyPad81[3];       // +0x81
    DWORD         bMoving;           // +0x84 a move is in progress
    BYTE          byTurnFlags;       // +0x88
    BYTE          abyPad89[3];       // +0x89
    float         fSpeedScale;       // +0x8C 1.0 after construction (at most 3.0)
    float         fUnknown90;        // +0x90
    BYTE          byUnknown94;       // +0x94
    BYTE          abyPad95[3];       // +0x95
    float         fUnknown98;        // +0x98
    float         fUnknown9C;        // +0x9C
    float         fUnknownA0;        // +0xA0
    BYTE          bTurning;          // +0xA4
    BYTE          abyPadA5[3];       // +0xA5
    float         fTargetHeading;    // +0xA8
    DWORD         dwPendingAction;   // +0xAC
    DWORD         dwUnknownB0;       // +0xB0
    DWORD         adwUnknownB4[3];   // +0xB4 not touched by the ctor or Initialize
};

// The owner of the locally driven controller (SetActive), i.e. the local character.
extern CICharactor* g_pLocalMovementOwner;   // 0x00EEF5F0

C_ASSERT(sizeof(SMovementCtl) == 0xC0);
C_ASSERT(offsetof(SMovementCtl, afSpeed)        == 0x04);
C_ASSERT(offsetof(SMovementCtl, bLocalControl)  == 0x0C);
C_ASSERT(offsetof(SMovementCtl, bRun)           == 0x10);
C_ASSERT(offsetof(SMovementCtl, curPos)         == 0x14);
C_ASSERT(offsetof(SMovementCtl, startPos)       == 0x30);
C_ASSERT(offsetof(SMovementCtl, destPos)        == 0x4C);
C_ASSERT(offsetof(SMovementCtl, adwRotation)    == 0x68);
C_ASSERT(offsetof(SMovementCtl, adwTargetRot)   == 0x74);
C_ASSERT(offsetof(SMovementCtl, byMode)         == 0x80);
C_ASSERT(offsetof(SMovementCtl, bMoving)        == 0x84);
C_ASSERT(offsetof(SMovementCtl, byTurnFlags)    == 0x88);
C_ASSERT(offsetof(SMovementCtl, fSpeedScale)    == 0x8C);
C_ASSERT(offsetof(SMovementCtl, byUnknown94)    == 0x94);
C_ASSERT(offsetof(SMovementCtl, bTurning)       == 0xA4);
C_ASSERT(offsetof(SMovementCtl, fTargetHeading) == 0xA8);
C_ASSERT(offsetof(SMovementCtl, dwPendingAction)== 0xAC);
C_ASSERT(offsetof(SMovementCtl, dwUnknownB0)    == 0xB0);
