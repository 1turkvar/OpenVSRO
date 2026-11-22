#include "SR_GameServer/GObjPC.h"

#include <string>
#include <strsafe.h>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RecordT.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/AsyncQuery.h"
#include "SR_GameServer/AsyncQuery_MutatedItem.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameItem.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObjNPCNPC.h"
#include "SR_GameServer/LogBuilder.h"
#include "SR_GameServer/GObjPC_Calls.h"

// GObjPC_Gacha.cpp: the changes of an item record of a player that go to the database as an
// AQ_MutatedItem (sub_4EF8B0), the gacha items (3-3-14-1 tickets, 3-3-14-2 capsules; sub_4ED910,
// sub_4EDD20, sub_4EDF80) and slot 141 (the reference item of an inventory item changes).

namespace
{

// The inventory slots an item record of slot 141 / sub_4EF8B0 may change (13 .. 111).
inline BOOL PC_IsInventorySlot(unsigned int nSlot)
{
    return (unsigned int)(nSlot - 13) <= 0x62;
}

// The dirty group of the record is set (the __allshl test of the original).
inline BOOL Record_IsGroupDirty(const CDBRecord* pRecord, int nGroup)
{
    return (pRecord->m_qwDirty & ((unsigned __int64)1 << nGroup)) != 0;
}

// The entries of a capsule (MagParam[2 ..], two 64-bit values each): byte 0 is 1, byte 1 the
// kind of the value, bytes 2 / 3 .. the parameter; the second value the amount.
enum
{
    GACHA_VALUE_DATA        = 'D',
    GACHA_VALUE_MAGIC_OPT   = 'M',
    GACHA_VALUE_OPT_LEVEL   = 'O',
    GACHA_VALUE_VARIANCE    = 'V',
};

// The values of a ITEM_OPTION_BLOCK that are set.
enum
{
    ITEM_MUTATION_VARIANCE  = 0x01,
    ITEM_MUTATION_MAGIC_OPT = 0x02,
    ITEM_MUTATION_OPT_LEVEL = 0x04,
    ITEM_MUTATION_DATA      = 0x08,
};

} // namespace

// sub_4EF8B0 (__stdcall; sub_4ED910, sub_4EDD20): the record of the item in an inventory slot
// (13 .. 111, asserted) was changed: bit 0 resolves the reference object again; the bits 1 / 2
// / 3 / 4 / 5 stay only while the groups 3 / 4 / 2 / 2 / 5 of the record are dirty. The left
// bits go to the database (AQ_MutatedItem, the result of its Init is not tested) and to the
// player (0x3040). 1 when nothing is left; 0 without the item or when the post fails.
BOOL GObjPC_SaveMutatedItem(CGObjPC* pPC, BYTE bySlot, BYTE byFlags, DWORD dw28, WORD w50,
                            DWORD dw54)
{
    if ((BYTE)(bySlot - 13) > 0x62)
    {
        BSAssertFail();
        return FALSE;
    }
    CGItem* pItem = pPC->GetInventoryItem(bySlot);
    if (!pItem)
        return FALSE;
    CInstanceItem* pRecord = (CInstanceItem*)pItem->m_pRecord;
    if (byFlags & MUTATED_ITEM_REFITEMID)
    {
        pRecord->m_pRefObj = NULL;
        pRecord->ResolveRefObj();
    }
    if ((byFlags & 0x02) && !Record_IsGroupDirty(pRecord, 3))
        byFlags &= ~0x02;
    if ((byFlags & 0x04) && !Record_IsGroupDirty(pRecord, 4))
        byFlags &= ~0x04;
    if ((byFlags & 0x08) && !Record_IsGroupDirty(pRecord, 2))
        byFlags &= ~0x08;
    if ((byFlags & 0x10) && !Record_IsGroupDirty(pRecord, 2))
        byFlags &= ~0x10;
    if ((byFlags & 0x20) && !Record_IsGroupDirty(pRecord, 5))
        byFlags &= ~0x20;
    if (!byFlags)
        return TRUE;

    AQ_MutatedItem* pJob = AQ_MutatedItem::Alloc();
    pJob->Init(byFlags, pPC->GetJID(), bySlot, pRecord, dw28, w50, dw54);
    // BUG(GS-715): the job is not released when the post fails.
    if (!GameDBJob_Post(pJob, 1))
        return FALSE;
    GObjPC_SendItemChange(NULL, pPC, bySlot, byFlags, 0, 0);
    return TRUE;
}

// sub_4ED910 (__stdcall player; sub_4C8130, interaction 18): every rented capsule (3-3-14-2,
// rent state 1) of the inventory from slot 13 becomes the ticket it came from again: the
// RefItemID from MagParam[0], the count of an expendable from MagParam[1] (else 0), and the
// values of its entries are gathered (the magic parameters are cleared: with up to two only
// they are zeroed). The record is saved (flags 0x27, 0x37 for equipment, 0x2F for expendables)
// and logged (0x71). 0 when a save fails (the rest stays), else 1.
BOOL GObjPC_Sub4ED910(CGObjChar* pChar)
{
    CGObjPC* pPC = static_cast<CGObjPC*>(pChar);
    BOOL bResult = TRUE;
    int nCapacity = pPC->m_Inventory.m_nCapacity;
    for (int nSlot = 13; nSlot < nCapacity; ++nSlot)
    {
        CGItem* pItem = pPC->m_Inventory.GetItem(nSlot);
        if (!pItem || !pItem->IsTypeID_3_3_14_2() || GItem_GetRentState(pItem) != 1)
            continue;
        WORD wTypeID;
        GObj_GetTID(pItem, &wTypeID);
        CInstanceItem* pRecord = (CInstanceItem*)pItem->m_pRecord;
        const CDBTableInfo& info = CInstanceItem::s_TableInfo;
        DBRecord_SetColumn(pRecord, info, pRecord->RefItemID, (int)(DWORD)pRecord->MagParam[0],
                           0);
        pRecord->m_pRefObj = NULL;
        pRecord->ResolveRefObj();
        WORD wRefTypeID = *(const WORD*)((const BYTE*)pRecord->m_pRefObj + 0x80);
        if (InstanceItem_IsTypeID(wRefTypeID, 3))
            DBRecord_SetColumn(pRecord, info, pRecord->Data, (int)(DWORD)pRecord->MagParam[1],
                               2);
        else
            DBRecord_SetColumn(pRecord, info, pRecord->Data, 0, 2);

        ITEM_OPTION_BLOCK mutation;
        ItemOptionBlock_Reset(&mutation);
        BYTE byParamNum = pRecord->MagParamNum;
        if (byParamNum <= 2)
        {
            for (unsigned int i = 0; i < pRecord->MagParamNum; ++i)
            {
                if (i >= 12)
                    BSAssertFail();
                DBRecord_SetColumn(pRecord, info, pRecord->MagParam[i], 0, 5);
            }
            DBRecord_SetColumn(pRecord, info, pRecord->MagParamNum, 0, 5);
        }
        else
        {
            int nValues = byParamNum - 2;
            DBRecord_SetColumn(pRecord, info, pRecord->MagParamNum, 0, 5);
            const __int64* pEntry = &pRecord->MagParam[2];
            for (int n = ((nValues - 1) >> 1) + 1; n; --n, pEntry += 2)
            {
                const BYTE* pbyEntry = (const BYTE*)pEntry;
                if (pbyEntry[0] != 1)
                {
                    BSAssertFail();
                    continue;
                }
                BYTE byKind = pbyEntry[1];
                BYTE byLevel = pbyEntry[2];
                DWORD dwParam = (DWORD)(pEntry[0] >> 24);
                __int64 nAmount = pEntry[1];
                switch (byKind)
                {
                case GACHA_VALUE_DATA:
                    mutation.dwFlags |= ITEM_MUTATION_DATA;
                    mutation.dwData = (DWORD)nAmount;
                    break;
                case GACHA_VALUE_MAGIC_OPT:
                    {
                        RefMagicOptGroupByName* pGroup = ((RefMagicOptTables*)(
                            (BYTE*)GetSingleton_CGameReferenceData() + 0x268))->FindMagicOptById(
                                dwParam);
                        if (!pGroup)
                        {
                            BSAssertFail();
                            break;
                        }
                        RefMagicOptLevel* pLevel = MagOptEachLevel_FindByID(pGroup, byLevel);
                        if (!pLevel)
                        {
                            BSAssertFail();
                            break;
                        }
                        BYTE byIndex = mutation.byMagParamNum;
                        if (byIndex < 12)
                        {
                            mutation.dwFlags |= ITEM_MUTATION_MAGIC_OPT;
                            mutation.anMagParam[byIndex] =
                                ((__int64)(DWORD)nAmount << 32) | pLevel->ID;
                            mutation.byMagParamNum = byIndex + 1;
                        }
                    }
                    break;
                case GACHA_VALUE_OPT_LEVEL:
                    mutation.dwFlags |= ITEM_MUTATION_OPT_LEVEL;
                    mutation.byOptLevel = (BYTE)nAmount;
                    break;
                case GACHA_VALUE_VARIANCE:
                    mutation.dwFlags |= ITEM_MUTATION_VARIANCE;
                    mutation.nVariance = nAmount;
                    break;
                default:
                    BSAssertFail();
                    break;
                }
            }
        }
        if (!g_pGameReferenceData)
            BSAssertFail();
        ItemMutation_Apply(pRecord, &mutation);
        // BUG(GS-714): a message of the network engine is taken for every capsule and never
        // used or released.
        g_pBSNet->AllocMsg(FALSE);

        BYTE byFlags = 0x27;
        if (!pRecord->m_pRefObj)
            BSAssertFail();
        WORD wNewTypeID = *(const WORD*)((const BYTE*)pRecord->m_pRefObj + 0x80);
        if (InstanceItem_IsTypeID(wNewTypeID, 1))
        {
            byFlags = 0x37;
        }
        else
        {
            if (!pRecord->m_pRefObj)
                BSAssertFail();
            if (InstanceItem_IsTypeID(*(const WORD*)((const BYTE*)pRecord->m_pRefObj + 0x80), 3))
                byFlags = 0x2F;
        }
        bResult = GObjPC_SaveMutatedItem(pPC, (BYTE)nSlot, byFlags, 2, wTypeID, 0);
        if (!bResult)
            return FALSE;
        GetSingleton_CLogBuilder()->LogItem(pPC, NULL, 0x71, (BYTE)nSlot, 0xFF,
                                            (DWORD)pRecord->Data, 0, NULL, NULL, 0);
    }
    return bResult;
}

// sub_4EDD20 (the parameter index in ecx; player, slot, RefItemID, count, reward pushed;
// sub_4C7E20): the ticket (3-3-14-1) of the slot becomes the capsule (3-3-14-2) whose code name
// is Desc of its parameter nIndex: MagParam[0] the RefItemID, [1] the count, then two values for
// each entry of the reward that starts with 1. The record is saved (flags 0x21). 0 on failure
// (RefItemID 0 asserted).
BOOL GObjPC_ExchangeGachaItem(BOOL bWin, CGObjChar* pChar, BYTE bySlot, DWORD dwRefItemID,
                              WORD wCount, const RefGachaItemSetRow* pReward)
{
    int nIndex = (int)bWin;
    CGObjPC* pPC = static_cast<CGObjPC*>(pChar);
    if (!dwRefItemID)
    {
        BSAssertFail();
        return FALSE;
    }
    CGItem* pItem = pPC->m_Inventory.GetItem(bySlot);
    if (!pItem || !pItem->IsTypeID_3_3_14_1())
        return FALSE;
    const RefObjCommon* pRef;
    {
        const char* pszCodeName = nIndex >= 0 ? GItem_GetRefParamDesc(nIndex, pItem) : NULL;
        std::string strCodeName(pszCodeName);
        pRef = (const RefObjCommon*)GameReferenceData_FindObjByCodeName(
            GetSingleton_CGameReferenceData(), strCodeName);
    }
    if (!pRef)
        return FALSE;
    if (!InstanceItem_IsTypeID(*(const WORD*)((const BYTE*)pRef + 0x80), 3, 14, 2))
        return FALSE;

    CInstanceItem* pRecord = (CInstanceItem*)pItem->m_pRecord;
    WORD wOldTypeID = InstanceObj_GetTypeID(pRecord);
    const CDBTableInfo& info = CInstanceItem::s_TableInfo;
    DBRecord_SetColumn(pRecord, info, pRecord->RefItemID, pRef->ID, 0);       // sub_42EC60
    DBRecord_SetColumn(pRecord, info, pRecord->MagParamNum, 2, 5);           // sub_42EC80
    DBRecord_SetColumn(pRecord, info, pRecord->MagParam[0], (__int64)dwRefItemID, 5);
    DBRecord_SetColumn(pRecord, info, pRecord->MagParam[1], (__int64)wCount, 5);

    const std::vector<const BYTE*>& vecEntry = *(const std::vector<const BYTE*>*)(
        *(const BYTE* const*)((const BYTE*)pReward + 0x98) + 4);
    unsigned int nParam = 2;
    for (unsigned int i = 0; i < vecEntry.size(); ++i)
    {
        const BYTE* pEntry = vecEntry[i];
        if (pRecord->MagParamNum > 12)
            BSAssertFail();
        if (pRecord->MagParamNum > 9)
            BSAssertFail();
        if (pEntry[0] != 1)
            continue;
        InstanceItem_SetMagParam(pRecord, nParam, (__int64)PackBytes3Dword(pEntry));
        InstanceItem_SetMagParam(pRecord, nParam + 1, *(const __int64*)(pEntry + 8));
        DBRecord_SetColumn(pRecord, info, pRecord->MagParamNum,
                           (BYTE)(pRecord->MagParamNum + 2), 5);
        nParam += 2;
    }
    return GObjPC_SaveMutatedItem(pPC, bySlot, 0x21, 1, wOldTypeID, (DWORD)pReward);
}

// sub_4EDF80 (capsule in eax, player in edi, the gacha request pushed; sub_4E73D0): 0xB118 (1,
// the notice flag: Params[0] of the capsule's reference); with the flag (and the request's
// BYTE +0x14 when there is a request) 0x3120 with the RefItemID and the count to every player.
void GObjPC_SendGachaNotice(CGItem* pItem, CGObjPC* pPC, const BYTE* pRequest)
{
    if (!pItem)
    {
        BSAssertFail();
        return;
    }
    CInstanceItem* pRecord = (CInstanceItem*)pItem->m_pRecord;
    const BYTE* pRef = (const BYTE*)pRecord->m_pRefObj;
    if (!InstanceItem_IsTypeID(*(const WORD*)(pRef + 0x80), 3, 14, 2))
    {
        BSAssertFail();
        return;
    }
    BYTE byNotice = pRef[0x2A0];
    CMsg* pMsg = pPC->AllocMsgForPeer(0xB118);
    BYTE byOne = 1;
    pMsg->WriteBytes(&byOne, 1);
    pMsg->WriteBytes(&byNotice, 1);
    pPC->SendMsgToPeer(pMsg);
    if (!byNotice || (pRequest && !pRequest[0x14]))
        return;
    DWORD dwRefItemID = (DWORD)pRecord->MagParam[0];
    DWORD dwCount = (WORD)pRecord->MagParam[1];
    CMsg* pNotice = GameMsg_Alloc(0x3120);
    pNotice->WriteBytes(&dwRefItemID, 4);
    pNotice->WriteBytes(&dwCount, 2);
    // BUG(GS-714): the broadcast notice is not released (as GS-061).
    GetSingleton_CGameWorldMgr()->Broadcast(pNotice);
}

// 141 (0x4EFB60): the item in an inventory slot (13 .. 111, asserted) becomes the reference item
// of the code name: the RefItemID, the reference object again, the REFITEMID update as a brutal
// query and 0x3040 (mask 1) to the player. 1 also when it is that item already; 0 without the
// item or the reference, or when the statement does not fit (asserted).
int CGObjPC::MutateItemAt(DWORD dwArg1, DWORD dwArg2)
{
    if (!PC_IsInventorySlot(dwArg1))
    {
        BSAssertFail();
        return 0;
    }
    CGItem* pItem = GetInventoryItem((int)dwArg1);
    if (!pItem)
        return 0;
    const RefObjCommon* pRef;
    {
        std::string strCodeName((const char*)dwArg2);
        pRef = (const RefObjCommon*)GameReferenceData_FindObjByCodeName(
            GetSingleton_CGameReferenceData(), strCodeName);
    }
    if (!pRef)
        return 0;
    DWORD dwRefItemID = pRef->ID;
    if (pItem->GetRefObjID() == dwRefItemID)
        return 1;
    CInstanceItem* pRecord = (CInstanceItem*)pItem->m_pRecord;
    DBRecord_SetColumn(pRecord, CInstanceItem::s_TableInfo, pRecord->RefItemID, (int)dwRefItemID,
                       0);
    pRecord->m_pRefObj = NULL;
    pRecord->ResolveRefObj();
    char szQuery[0xC00];
    if (StringCchPrintfA(szQuery, 0xC00, "UPDATE _ITEMS SET REFITEMID = %d WHERE ID64 = %I64d",
                         dwRefItemID, pRecord->ID64) != S_OK)
    {
        BSAssertFail();
        return 0;
    }
    AQ_BrutalQuery::Post(szQuery);
    CMsg* pMsg = AllocMsgForPeer(0x3040);
    BYTE abyHead[2];
    abyHead[0] = (BYTE)dwArg1;
    abyHead[1] = 1;
    pMsg->WriteBytes(&abyHead[0], 1);
    pMsg->WriteBytes(&abyHead[1], 1);
    pMsg->WriteBytes(&dwRefItemID, 4);
    SendMsgToPeer(pMsg);
    return 1;
}
