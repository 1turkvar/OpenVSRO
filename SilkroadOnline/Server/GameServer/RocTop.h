#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

// RocTop.h: leaf functions of the Roc top world (CGameWorld_RocTop, ROCTOP_WORLD_EVENT_HANDLERS,
// CGameSJ_Roc) and of its manager 0xD6A9F8 (created by sub_649DA0; the class comes with a later
// chunk, CManager_D6A9F8 stands for it).

class CManager_D6A9F8;

// The world key the manager keeps at +4 (WORD world ID, WORD layer).
struct ROC_WORLD_KEY
{
    WORD    wWorldID;       // +0
    WORD    wLayer;         // +2
};

// sub_64A990 (out in eax, manager in ecx; CGameWorld_RocTop::vf16 and the OnUpdate /
// OnTimer_Second_WorldClosed handlers): a copy of the world key +4. Returns pOut.
ROC_WORLD_KEY* Manager_D6A9F8_GetWorldKey(ROC_WORLD_KEY* pOut, CManager_D6A9F8* pMgr);
// sub_64ABA0 (manager in ecx; the OnUpdate / OnSealStoneSpawnMonsterDead handlers): the
// counter +0x18 is 0 or less (signed).
BOOL Manager_D6A9F8_IsCounter18Empty(CManager_D6A9F8* pMgr);
// sub_64AC80 (text in edi; CGameWorld_RocTop::vf16, the OnUpdate handler, sub_649E90,
// sub_649FD0): 0x7808 to the shard manager carrying 0x300C, WORD 0x0C16 and the text (the notices
// UIIT_MSG_QUEST_ROC_APPEAR / _DISAPPEAR). Returns the ReleaseMsg result, 0 without a packet.
LONG RocTop_SendNotice(const std::string& strText);
