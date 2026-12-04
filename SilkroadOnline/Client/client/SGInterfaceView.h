#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "SNavDeadreckonView.h"

class CGWnd;
class CAutoPotion;
struct SIFHelperBubbleView;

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
    BYTE   reserved_62C[0x1C];    // +0x62C .. +0x647
    BYTE   byUnknown648;          // +0x648  inlined getter 0x778EE0 (CICPlayer::OnTimer's death message box)
    BYTE   reserved_649[0x63];    // +0x649 .. +0x6AB
    SNavDeadreckonView deadreckon; // +0x6AC  CNavigationDeadreckon (view of +0x6AC .. +0x6F7)
    DWORD  dwUnknown6F8;          // +0x6F8
    CAutoPotion* pAutoPotion;     // +0x6FC  the auto-potion settings (CICPlayer::SetMaxHealth / SetMaxMana)
    BYTE   reserved_700[0x1C];    // +0x700 .. +0x71B
    BYTE   bHideStatusBars;       // +0x71C  no status bar is drawn over characters while set
    BYTE   reserved_71D[0x13];    // +0x71D .. +0x72F
    SIFHelperBubbleView* pHelperBubble; // +0x730  CIFHelperBubbleWindow, the tooltip bubble (inlined
                                  //         getter 0x798DB0; CIFWnd::ShowTooltip / OnWndMessage)
    BYTE   reserved_734[0x14];    // +0x734 .. +0x747
    BYTE   msgBoxManager[0x4];    // +0x748  CMessageBoxManager member (unported; only its address is
                                  //         taken, inlined getter 0x778B90); extent not recovered
    BYTE   reserved_74C[0x68];    // +0x74C .. +0x7B3
    BYTE   byUnknown7B4;          // +0x7B4  inlined getter 0x7992E0: while set, CIFWnd::CloseWindow
                                  //         closes the store through the inventory toggle
    BYTE   reserved_7B5[0x67];    // +0x7B5 .. +0x81B
    DWORD  dwUnknown81C;          // +0x81C  CICharactor::UpdateNameColor
};
C_ASSERT(offsetof(SGInterfaceView, pQuickStateWnd)     == 0x3B0);
C_ASSERT(offsetof(SGInterfaceView, pQuickStateHalfWnd) == 0x3B4);
C_ASSERT(offsetof(SGInterfaceView, byUnknown3CE)       == 0x3CE);
C_ASSERT(offsetof(SGInterfaceView, dwSubstituteRefObjId) == 0x4E8);
C_ASSERT(offsetof(SGInterfaceView, dwSelectedObjectId) == 0x628);
C_ASSERT(offsetof(SGInterfaceView, byUnknown648)       == 0x648);
C_ASSERT(offsetof(SGInterfaceView, deadreckon)         == 0x6AC);
C_ASSERT(offsetof(SGInterfaceView, pAutoPotion)        == 0x6FC);
C_ASSERT(offsetof(SGInterfaceView, pHelperBubble)      == 0x730);
C_ASSERT(offsetof(SGInterfaceView, msgBoxManager)      == 0x748);
C_ASSERT(offsetof(SGInterfaceView, byUnknown7B4)       == 0x7B4);
C_ASSERT(offsetof(SGInterfaceView, bHideStatusBars)    == 0x71C);
C_ASSERT(offsetof(SGInterfaceView, dwUnknown81C)       == 0x81C);
