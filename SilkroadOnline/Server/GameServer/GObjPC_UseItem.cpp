// GObjPC_UseItem.cpp: the item use request of a player (part 41, "PC::UseItem").

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/GuildCommon.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "GameServer/EventArg.h"
#include "GameServer/FleaMarket.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameNet.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GItem.h"
#include "GameServer/GObjChar.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPC_Requests.h"
#include "GameServer/GStorage.h"
#include "GameServer/LogBuilder.h"

// Provided by GS43: sub_51DC70 / sub_51DC30 (TypeID in eax): the item TypeIDs 3-3-12-1 .. 3
// and 3-3-1-8 (not bionic).
BOOL TypeID_Is3_3_12_1to3(const WORD* pwTypeID);
BOOL TypeID_Is3_3_1_8(const WORD* pwTypeID);
// Provided by GS59: sub_580380 (__stdcall): the use of the item raises the item event of the
// quests of the player; TRUE when a quest took it.
BOOL __stdcall QuestManager_RaiseUseItemEvent(Quest::CQuestManager* pMgr, CGObjPC* pPC,
                                              CGItem* pItem);
// Provided by GS90: DB_AddFlagEventParticipant (0x6480E0, player in esi; the flag world manager
// the caller fetches before is not used): exec _AddFlagEventParticipant of the player.
BOOL FlagWorldManager_AddEventParticipant(CFlagWorldManager* pMgr, CGObjPC* pPC);
// Provided by GS90: the cool times of the block +0x1F40: sub_64C040 (CoolTimeID in eax, block
// and RefObjID pushed) TRUE when every cool time group of the ID is over; sub_64C320 (block in
// ecx) starts the cool time of the item.
BOOL Block1F40_IsCoolTimeOver(int nCoolTimeID, PC_BLOCK_1F40* pBlock, DWORD dwRefObjID);
void Block1F40_StartCoolTime(PC_BLOCK_1F40* pBlock, DWORD dwRefObjID, int nCoolTimeID,
                             int nCoolTime, __int64 nSerial);

namespace
{

const WORD MSG_USE_ITEM_ACK         = 0xB04C;
const WORD MSG_USE_ITEM_REGION      = 0x305C;

// The inventory slots an item may be used from (13 .. 111).
const BYTE USE_ITEM_FIRST_SLOT      = 13;
const BYTE USE_ITEM_SLOT_RANGE      = 0x62;

// The events of the player's event handlers fired around the use (kind 0 before, kind 2 after).
const int  EVENT_USE_ITEM           = 12;

// The query block of slot 145 that refuses the use.
const DWORD QB_USE_ITEM             = 8;

// The log operation of a used cash item.
const BYTE LOG_OP_USE_ITEM          = 0x10;

// RefObjCommon::SpecialFlag1 bits: 2 flag event item, 1 needs an owner.
const DWORD SPECIAL_FLAG_FLAG_EVENT = 2;
const DWORD SPECIAL_FLAG_OWNED      = 1;

const DWORD USE_ITEM_ERR_SLOT       = 0x1806;
const DWORD USE_ITEM_ERR_NO_ITEM    = 0x1809;
const DWORD USE_ITEM_ERR_COUNT      = 0x1814;
const DWORD USE_ITEM_ERR_DELETE     = 0x1811;
const DWORD USE_ITEM_ERR_STATE      = 0x1835;
const DWORD USE_ITEM_ERR_RENT       = 0x183D;
const DWORD USE_ITEM_ERR_CANT_USE   = 0x183E;
const DWORD USE_ITEM_ERR_COOL_TIME  = 0x185B;
const DWORD USE_ITEM_ERR_BLOCKED    = 0x185F;
const DWORD USE_ITEM_ERR_LIFE       = 0x1889;
const DWORD USE_ITEM_ERR_GUILD      = 0x18CB;
const DWORD USE_ITEM_ERR_SIEGE      = 0x18F3;

// The common error tail (loc_511150): the rest of the request is skipped and {2, WORD error}
// answered; a broken stack count or a failed delete disconnects the player.
void SendUseItemError(CGObjPC* pPC, CMsg* pMsg, DWORD dwResult)
{
    pMsg->SkipRemaining();
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_USE_ITEM_ACK);
    BYTE byFlag = 2;
    pAck->WriteBytes(&byFlag, 1);
    pAck->WriteBytes(&dwResult, 2);
    pPC->SendMsgToPeer(pAck);
    WORD wResult = (WORD)dwResult;
    if (wResult == USE_ITEM_ERR_COUNT || wResult == USE_ITEM_ERR_DELETE)
    {
        LogPrintf(0x1000000, "PC::UseItem error occurred!! [error_code: %d]", wResult);
        GObjPC_Disconnect(pPC, 4);
    }
}

// The use event with the player and the item; TRUE when a handler took it (3).
BOOL FireUseItemEvent(CGObjPC* pPC, int nKind, CGItem* pItem)
{
    CGameEventArg arg;
    arg.WriteDWORD((DWORD)pPC);
    arg.WriteDWORD((DWORD)pItem);
    return pPC->m_EventHandlers.Fire(nKind, EVENT_USE_ITEM, &arg) == 3;
}

} // namespace

// The slot byte and the TypeID WORD of the item are read; the item is used through its slot 306
// (DoJob) while it is locked. The answer is {1, slot, count left, TypeID}; 0x305C {player ID,
// RefObjID} goes to the region and the cool time of the item starts. A handler that takes one of
// the use events answers the error with the result so far (1 for the first event).
void GObjPC_OnUseItemReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (pPC->m_SkillBlock.m_dw214)
    {
        GObjPC_SendError(pPC, MSG_USE_ITEM_ACK, (WORD)USE_ITEM_ERR_CANT_USE);
        return;
    }
    // The request of an older client is logged; the player is disconnected and the item is
    // still used.
    if (!(*pMsg->m_pSize & 0x8000))
    {
        GObjPC_Disconnect(pPC, 4);
        LogPrintf(0x2000000, "Not Encoded Item Request (%s)", pPC->GetCharName());
    }
    if (pPC->QB_IsBlocked(QB_USE_ITEM))
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_USE_ITEM_ACK, (WORD)USE_ITEM_ERR_BLOCKED);
        return;
    }
    BYTE* pLifeState = pPC->m_pLifeState;
    if (pLifeState[6] != 0 && pLifeState[6] != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_USE_ITEM_ACK, (WORD)USE_ITEM_ERR_STATE);
        return;
    }
    if (pLifeState[4] == 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_USE_ITEM_ACK, 2);
        return;
    }

    int nCount = 0;
    WORD wTypeID = 0;
    DWORD dwSourceID = pPC->m_dwGameID;
    BYTE bySlot;
    *pMsg >> bySlot;
    *pMsg >> wTypeID;
    DWORD dwResult = 1;
    if ((BYTE)(bySlot - USE_ITEM_FIRST_SLOT) > USE_ITEM_SLOT_RANGE)
    {
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_SLOT);
        return;
    }
    CGItem* pItem = pPC->m_Inventory.GetItem(bySlot);
    if (!pItem)
    {
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_NO_ITEM);
        return;
    }
    if (GItem_GetRentState(pItem) != 1)
    {
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_RENT);
        return;
    }
    if (!pPC->m_EventHandlers.IsEventBlocked(0, EVENT_USE_ITEM) &&
        FireUseItemEvent(pPC, 0, pItem))
    {
        SendUseItemError(pPC, pMsg, dwResult);
        return;
    }

    WORD wTID;
    BOOL bJobItem = TypeID_Is3_3_13(GObj_GetTID(pItem, &wTID)) &&
                    (*GObj_GetTID(pItem, &wTID) & 0xF800) == 0x3000;
    if (pPC->GetLifeState() != 1 && (pPC->GetLifeState() != 2 || !bJobItem))
    {
        pMsg->SkipRemaining();
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_LIFE);
        return;
    }
    if (!pItem->CanUse())
    {
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_CANT_USE);
        return;
    }
    if (*GObj_GetTID(pItem, &wTID) != wTypeID)
    {
        SendUseItemError(pPC, pMsg, 3);
        return;
    }
    if (!GItem_HasID64(pItem))
    {
        SendUseItemError(pPC, pMsg, 3);
        return;
    }
    if (pItem->IsExpendables() == 1 && pItem->GetStockCount() <= 0)
    {
        BSAssertFail();
        pItem->SetStockCount(1);
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_COUNT);
        return;
    }
    const RefObjItem* pRef = static_cast<const RefObjItem*>(GItem_GetRecord(pItem)->m_pRefObj);
    if ((DWORD)pRef->CoolTime > 0 &&
        !Block1F40_IsCoolTimeOver(pRef->CoolTimeID, &pPC->m_Block1F40, pItem->GetRefObjID()))
    {
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_COOL_TIME);
        return;
    }
    if ((WORD)dwResult == 1 && (pItem->IsQuest_n_EventItem() || pItem->IsTypeID_3_3_15()))
    {
        pPC->StopMove(pPC->GetMoveAngle(), 1);
        GOBJ_POSITION pos;
        DWORD dwWorld = *(const DWORD*)pPC->GetWorldID(&pos);
        if (GameWorldMgr_IsSiegeWorld(GetSingleton_CGameWorldMgr(), (WORD)dwWorld))
        {
            SendUseItemError(pPC, pMsg, USE_ITEM_ERR_SIEGE);
            return;
        }
        if (pRef->SpecialFlag1 & SPECIAL_FLAG_FLAG_EVENT)
        {
            if (!pItem->m_pOwner)
            {
                BSAssertFail();
                SendUseItemError(pPC, pMsg, dwResult);
                return;
            }
            if (!FlagWorldManager_AddEventParticipant(GetSingleton_CFlagWorldManager(), pPC))
            {
                SendUseItemError(pPC, pMsg, 2);
                return;
            }
        }
        else if (!QuestManager_RaiseUseItemEvent(GetSingleton_CQuestManager(), pPC, pItem))
        {
            SendUseItemError(pPC, pMsg, 2);
            return;
        }
    }
    if (!GItem_CheckReqLevel(pItem, pPC, (WORD*)&dwResult))
    {
        SendUseItemError(pPC, pMsg, dwResult);
        return;
    }
    if (pRef->GP > 0)
    {
        CGuildCommon* pGuild = (CGuildCommon*)pPC->m_pGuildMember;
        if (!pGuild || !pGuild->IsMemberMaster((DWORD)pPC->GetID64()))
        {
            SendUseItemError(pPC, pMsg, USE_ITEM_ERR_GUILD);
            return;
        }
    }
    if ((pRef->SpecialFlag1 & SPECIAL_FLAG_OWNED) && !pItem->m_pOwner)
    {
        BSAssertFail();
        SendUseItemError(pPC, pMsg, dwResult);
        return;
    }

    DWORD dwRefObjID = pItem->GetRefObjID();
    __int64 nSerial = pItem->GetSerial();
    DWORD dwTID = *GObj_GetTID(pItem, &wTID);
    wTypeID = (WORD)dwTID;
    pItem->SetItemLock(1);
    dwResult = pItem->DoJob(&nCount, pMsg, (DWORD)&dwSourceID);
    pItem->SetItemLock(0);
    if (!pPC->m_EventHandlers.IsEventBlocked(2, EVENT_USE_ITEM) &&
        FireUseItemEvent(pPC, 2, pItem))
    {
        SendUseItemError(pPC, pMsg, dwResult);
        return;
    }
    if ((WORD)dwResult == 1 &&
        (TypeID_IsCashItem(&wTypeID) || TypeID_Is3_3_12_1to3(&wTypeID) ||
         TypeID_Is3_3_1_8(&wTypeID)) &&
        !TypeID_Is3_3_1_1(&wTypeID) && !TypeID_Is3_3_1_2(&wTypeID))
    {
        GetSingleton_CLogBuilder()->LogItem(pPC, NULL, LOG_OP_USE_ITEM, bySlot, 0xFF, nCount,
                                            dwRefObjID, NULL, NULL, 0);
    }
    if (nCount)
    {
        if ((WORD)dwResult != 1)
        {
            SendUseItemError(pPC, pMsg, dwResult);
            return;
        }
        pItem->SetStockCount(nCount);
    }
    // The last item of the stack is deleted whatever slot 306 answered.
    else if (!pPC->DelItem_EXT(0, bySlot, (DWORD)-1, (DWORD)&dwResult, 2, 0))
    {
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_DELETE);
        return;
    }
    if ((WORD)dwResult != 1)
    {
        SendUseItemError(pPC, pMsg, dwResult);
        return;
    }

    CMsg* pAck = pPC->AllocMsgForPeer(MSG_USE_ITEM_ACK);
    DWORD dwCount = (WORD)nCount;
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pAck->WriteBytes(&bySlot, 1);
    pAck->WriteBytes(&dwCount, 2);
    pAck->WriteBytes(&dwTID, 2);
    pPC->SendMsgToPeer(pAck);
    CMsg* pRegion = GameMsg_Alloc(MSG_USE_ITEM_REGION);
    pRegion->WriteBytes(&dwSourceID, 4);
    pRegion->WriteBytes(&dwRefObjID, 4);
    GObj_SendToRegion(pPC, pRegion);
    if ((DWORD)pRef->CoolTime > 0)
        Block1F40_StartCoolTime(&pPC->m_Block1F40, dwRefObjID, pRef->CoolTimeID, pRef->CoolTime,
                                nSerial);
}
