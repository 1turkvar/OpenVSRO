#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "SNavDeadreckonView.h"

class CGWnd;

// SGInterfaceView: a minimal view of the game interface singleton CGInterface (pointer global
// 0x110F80C; unported). Only the fields the entity layer reads are named: the selected-object id
// that CIObject::Render's LOD debug log and CICharactor's labels compare with (inlined accessor
// 0x778B70, &this->+0x628), the two quick-state windows CICharactor::DrawStatusBars draws over a
// character (inlined getters 0x777A40 / 0x777A50), three flags (inlined getters 0x798DA0 and
// 0x779670; +0x3CE is read directly) and the movement-packet sender at +0x6AC that SMovementCtl drives.
// CGInterface derives from CObjChild at +0 (SMovementCtl::ApplyMovementPacket kills its timer 7).
struct SGInterfaceView
{
    BYTE   reserved_000[0x3B0];   // +0x000 .. +0x3AF
    CGWnd* pQuickStateWnd;        // +0x3B0  CIFQuickStateWnd: HP / MP bars of a player
    CGWnd* pQuickStateHalfWnd;    // +0x3B4  CIFQuickStateHalfWnd: HP bar of a monster / COS
    BYTE   reserved_3B8[0x16];    // +0x3B8 .. +0x3CD
    BYTE   byUnknown3CE;          // +0x3CE  CICharactor::ProcessActionFlagKind3
    BYTE   reserved_3CF[0x119];   // +0x3CF .. +0x4E7
    DWORD  dwSubstituteRefObjId;  // +0x4E8  ref object a CICMonster of the substitute record takes (inline 0x778E00)
    BYTE   reserved_4EC[0x13C];   // +0x4EC .. +0x627
    DWORD  dwSelectedObjectId;    // +0x628  GID of the selected object
    BYTE   reserved_62C[0x80];    // +0x62C .. +0x6AB
    SNavDeadreckonView deadreckon; // +0x6AC  CNavigationDeadreckon (view of +0x6AC .. +0x6F7)
    BYTE   reserved_6F8[0x24];    // +0x6F8 .. +0x71B
    BYTE   bHideStatusBars;       // +0x71C  no status bar is drawn over characters while set
    BYTE   reserved_71D[0xFF];    // +0x71D .. +0x81B
    DWORD  dwUnknown81C;          // +0x81C  CICharactor::UpdateNameColor
};
C_ASSERT(offsetof(SGInterfaceView, pQuickStateWnd)     == 0x3B0);
C_ASSERT(offsetof(SGInterfaceView, pQuickStateHalfWnd) == 0x3B4);
C_ASSERT(offsetof(SGInterfaceView, byUnknown3CE)       == 0x3CE);
C_ASSERT(offsetof(SGInterfaceView, dwSubstituteRefObjId) == 0x4E8);
C_ASSERT(offsetof(SGInterfaceView, dwSelectedObjectId) == 0x628);
C_ASSERT(offsetof(SGInterfaceView, deadreckon)         == 0x6AC);
C_ASSERT(offsetof(SGInterfaceView, bHideStatusBars)    == 0x71C);
C_ASSERT(offsetof(SGInterfaceView, dwUnknown81C)       == 0x81C);
