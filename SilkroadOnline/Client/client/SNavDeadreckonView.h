#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SNavDeadreckonView: a minimal view of the unported CNavigationDeadreckon, the sender of the local
// character's movement packets. The game interface keeps one at CGInterface +0x6AC (CGInterface::m_navDeadreckon; see
// CGInterface.h). Only the fields SMovementCtl touches are named; no sizeof claim (CNavigationDeadreckon
// has more members past +0x48).
struct SNavDeadreckonView
{
    // 0x9EB470 (CNavigationDeadreckon::SendHeadingIfChanged, `retn 8`): send the heading packet
    // (0x7024, fallback 0x70C5) when fHeading differs from fLastSentHeading by more than a degree, or
    // always with bForce.
    void SendHeadingIfChanged(float fHeading, int bForce);

    // 0x9EB160 (inlined; ClearTurnSendState): forget the pending turn.
    void ClearTurnSendState() { dwTurnSendState = 0; }
    // 0x9EB130 (inlined; SetSendDelay): hold the next movement packet back for 500 ms.
    void SetSendDelay() { dwSendDelay = 500; }

    BYTE  reserved_00[0x40];   // +0x00 .. +0x3F
    float fLastSentHeading;    // +0x40 SMovementCtl::BeginMoveToPosition updates it for the local mover
    DWORD dwTurnSendState;     // +0x44 nonzero: a turn is being sent (SMovementCtl::UpdateMovementHeading
                               //       then keeps the target heading)
    DWORD dwSendDelay;         // +0x48
};

C_ASSERT(offsetof(SNavDeadreckonView, fLastSentHeading) == 0x40);
C_ASSERT(offsetof(SNavDeadreckonView, dwTurnSendState)  == 0x44);
C_ASSERT(offsetof(SNavDeadreckonView, dwSendDelay)      == 0x48);
