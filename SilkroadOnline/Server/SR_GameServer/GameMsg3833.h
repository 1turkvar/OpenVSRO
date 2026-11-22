#pragma once

#include <windows.h>

class CGObjPC;

// GameMsg3833.h: the teleports of the shard manager's 0x3833 message (GameMsg_5BA170,
// GameExtern.h, kinds 1 and 4). The player goes to the point (world region, region, position)
// through a teleport job of state 1 / 3 that owns a new AJ_TELEPORT_POINT (AJ_TARGET_POINT).

// sub_5BA520 (player in edx, position in ecx; world region pointer, region pushed; kind 4,
// answer 1 of the target): log 0xF4 (1, 0), the last teleport position, StopMove facing the move
// angle, the teleport with a timer of 5 s, then 0x7CE6 {6, the world region, the JID} to the
// shard manager. FALSE (asserted) when the point cannot be allocated, else TRUE.
BOOL GameMsg3833_TeleportAndReport(CGObjPC* pPC, const float* pPos,
                                   const DWORD* pdwWorldRegion, WORD wRegionID);

// sub_5BA690 (player in edx, position in ecx; world region pointer, region pushed; kind 1):
// FALSE for a player blocked for 0x20000 (slot 145), in a teleport (slot 72), in state 2 of
// its state block (+0x30 -> +0x0C) or with a cart (slot 187); else log 0x51 (1, 0), the last
// teleport position, StopMove and the teleport with timer 0 (it becomes 0.1 s); TRUE. FALSE
// (asserted) when the point cannot be allocated.
BOOL GameMsg3833_Teleport(CGObjPC* pPC, const float* pPos, const DWORD* pdwWorldRegion,
                          WORD wRegionID);
// sub_5BA490 (player in edi, world / layer key in esi; kind 4): 2 for an unknown world, 0x1C0B
// for a player in state 6 of its state block, 1 when the world's slot 20 lets the player into
// the layer, else the error code of its entry result (CGameWorldMgr::ToErrorCode) (ax).
WORD GameMsg3833_CheckEnterWorld(CGObjPC* pPC, const WORD* pwWorldLayer);

