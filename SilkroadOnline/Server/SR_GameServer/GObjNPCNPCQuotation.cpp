// CGObjNPCNPC: the item quotations of the special merchants (0x4C5D60, 0x4C81D0 .. 0x4C8F90).
#include "SR_GameServer/GObjNPCNPC.h"

#include <hash_map>
#include <set>
#include <stdlib.h>
#include <string>

#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"
#include "SR_GameServer/AsyncQuery.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/Observer.h"

namespace
{
    const char s_szNPCNPCFile[] =
        "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GObjNPCNPC.cpp";
    const char s_szClamp[] =
        "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d";

    // The reference object of a record (record +0x18).
    inline const BYTE* NPCQuot_GetRef(CGObj* pObj)
    {
        return *(const BYTE* const*)((const BYTE*)pObj->m_pRecord + 0x18);
    }
}

NPC_ITEM_QUOTATION* CGObjNPCNPC::FindQuotation(DWORD dwRefItemID)
{
    NPCQuotationMap::iterator it = m_mapQuotation.find(dwRefItemID);
    if (it == m_mapQuotation.end())
        return NULL;
    return &it->second;
}

// sub_4C81D0 (item in ecx, count pushed; sub_4C8D10): the reference price (slot 234) times the
// count, sign-extended; 0 without an item.
static __int64 NPCQuot_GetRefPriceOf(CGItem* pItem, int nCount)
{
    if (!pItem)
        return 0;
    return (__int64)(pItem->GetRefPrice() * nCount);
}

BOOL CGObjNPCNPC::IsShopItem(CGItem* pItem)
{
    if (!pItem || !m_pShop)
        return 0;
    return SilkmallItem_Sub867660(m_pShop, pItem->GetRefObjID());
}

void CGObjNPCNPC::LoadQuotations()
{
    if (!GetRefObjID())
        BSAssertFail();

    CDBRecordList listRecord;
    char szClause[0xC00];
    if (StringCchPrintfA(szClause, sizeof(szClause), "WHERE AssocNPC=%d", GetRefObjID()) != S_OK)
        BSAssertFail();
    if (!g_pShardDB)
        BSAssertFail();
    g_pShardDB->GetTable(9)->SelectWhere(szClause, 1, &listRecord, 1);  // result not checked
    if (listRecord.empty())
        BSAssertFail();

    for (CDBRecordList::iterator it = listRecord.begin(); it != listRecord.end(); ++it)
    {
        CInstanceQuot* pRecord = (CInstanceQuot*)*it;
        if (!pRecord->Service || !pRecord->BaseStockAmount)
        {
            if (!g_pShardDB)
                BSAssertFail();
            DBTable_ReleaseRecord(g_pShardDB->GetTable(9), pRecord);        // sub_972210
            continue;
        }

        if (pRecord->AssocNPC != (int)GetRefObjID())
            BSAssertFail();
        if (!g_pGameReferenceData)
            BSAssertFail();
        // A missing reference item is not checked (the original reads +0x9C of NULL).
        DWORD dwRefPrice =
            *(const DWORD*)(GameReferenceData_FindObj(g_pGameReferenceData, pRecord->RefItemID)
                            + 0x9C);

        NPC_ITEM_QUOTATION quot;
        quot.pRecord = pRecord;
        quot.dwBasePrice = dwRefPrice;
        float fFluctuate = (float)pRecord->FluctuateAmount;
        double dBaseStock = (double)pRecord->BaseStockAmount;
        int nUpper = (int)(__int64)((pRecord->BaseQuot - pRecord->Quot_LB) * fFluctuate / 0.01
                                    + dBaseStock);
        quot.nUpperStock = nUpper;
        int nLower = (int)(__int64)(dBaseStock
                                    - fFluctuate * (pRecord->Quot_UB - pRecord->BaseQuot) / 0.01);
        quot.nLowerStock = nLower;
        if ((DWORD)pRecord->CurStockAmount < (DWORD)(nLower - 1))
            BSAssertFail();
        if ((DWORD)pRecord->CurStockAmount > (DWORD)nUpper)
            BSAssertFail();

        float fRefPrice = (float)dwRefPrice;
        int nSteps = (pRecord->CurStockAmount - pRecord->BaseStockAmount)
                     / pRecord->FluctuateAmount;
        if (fRefPrice - nSteps * (double)0.01f <= 0.0)
            BSAssertFail();
        nSteps = (pRecord->CurStockAmount - pRecord->BaseStockAmount) / pRecord->FluctuateAmount;
        quot.dwPrice = (DWORD)(__int64)(fRefPrice - nSteps * (double)0.01f);
        if (!dwRefPrice)
            quot.dwBasePrice = 1;
        UpdateQuotationPrice(&quot);

        if (m_mapQuotation.find(pRecord->RefItemID) != m_mapQuotation.end())
            BSAssertFail();
        m_mapQuotation.insert(NPCQuotationMap::value_type(pRecord->RefItemID, quot)); // sub_4C9780
    }

    // Every item of the reference set +0x22C needs a quotation unless the shop lists it.
    if (!g_pGameReferenceData)
        BSAssertFail();
    const std::set<DWORD>& setItem =
        *(const std::set<DWORD>*)((const BYTE*)g_pGameReferenceData + 0x22C);
    std::set<DWORD>::const_iterator itItem = setItem.begin();
    if (!g_pGameReferenceData)
        BSAssertFail();
    for (; itItem != setItem.end(); ++itItem)                            // sub_425080
    {
        DWORD dwRefItemID = *itItem;
        if (m_mapQuotation.find(dwRefItemID) != m_mapQuotation.end())
            continue;
        if (SilkmallItem_Sub867660(m_pShop, dwRefItemID))
            continue;

        if (!g_pGameReferenceData)
            BSAssertFail();
        // sub_426110: the object hash +0x68; a missing object is read at NULL as the original.
        typedef stdext::hash_map<DWORD, const BYTE*> RefObjHash;
        const RefObjHash& hashObj =
            *(const RefObjHash*)((const BYTE*)g_pGameReferenceData + 0x68);
        RefObjHash::const_iterator itObj = hashObj.find(dwRefItemID);
        const BYTE* pObj = (itObj == hashObj.end()) ? NULL : itObj->second;
        const std::string& strCodeName = *(const std::string*)(pObj + 0x10);
        BSMessageBoxPrintf("Insert %s to the _ItemQuotation table", strCodeName.c_str());
        if (!BSAssertDialog(1596, s_szNPCNPCFile, "FALSE"))
            DebugBreak();
        exit(0);
    }
}

BOOL CGObjNPCNPC::UpdateQuotationPrice(NPC_ITEM_QUOTATION* pQuot)
{
    if (!pQuot->dwBasePrice)
        BSAssertFail();
    CInstanceQuot* pRecord = pQuot->pRecord;
    float fStep = (float)((double)(pRecord->CurStockAmount - pRecord->BaseStockAmount)
                          / pRecord->FluctuateAmount * 0.01);
    float fRate = pRecord->BaseQuot - fStep;
    if (pRecord->Quot_UB < pRecord->Quot_LB)
    {
        NetEngineLog(0x2000001, s_szClamp, (double)pRecord->Quot_LB, (double)pRecord->Quot_UB,
                     s_szNPCNPCFile, 1617);
        fRate = pRecord->Quot_LB;
    }
    if (pRecord->Quot_LB > fRate)
        fRate = pRecord->Quot_LB;
    else if (!(pRecord->Quot_UB > fRate))
        fRate = pRecord->Quot_UB;

    DWORD dwBasePrice = pQuot->dwBasePrice;
    DWORD dwOldPrice = pQuot->dwPrice;
    float fBasePrice = (float)dwBasePrice;
    DWORD dwRate = (DWORD)(__int64)(fRate * 100.0);
    float fRounded = (float)((double)dwRate / 100.0);
    int nDelta = (int)(fRounded * fBasePrice - fBasePrice);                // __ftol2_sse
    if (!(dwBasePrice + nDelta))
        BSAssertFail();
    pQuot->dwPrice = pQuot->dwBasePrice + nDelta;
    return dwOldPrice != pQuot->dwPrice;
}

void CGObjNPCNPC::UpdateAllQuotationPrices()
{
    for (NPCQuotationMap::iterator it = m_mapQuotation.begin(); it != m_mapQuotation.end();
         ++it)                                                          // sub_4CAAA0
        UpdateQuotationPrice(&it->second);
    BroadcastQuotation(NULL);
}

void CGObjNPCNPC::BroadcastQuotation(NPC_ITEM_QUOTATION* pQuot)
{
    CPublisher::ObserverSet& setObservers = m_RelationMgr.m_Publisher.m_setObservers;
    for (CPublisher::ObserverSet::iterator it = setObservers.begin(); it != setObservers.end();
         ++it)                                                          // sub_42A380
    {
        CGObjChar* pChar = (*it)->m_pOwner;
        if (pChar && pChar->IsPC())
            SendQuotation(pChar, pQuot);
    }
}

void CGObjNPCNPC::SendQuotation(CGObjChar* pTarget, NPC_ITEM_QUOTATION* pQuot)
{
    if (!pTarget->IHaveTradeItem())                                     // slot 186
        return;
    CMsg* pMsg = pTarget->AllocMsgForPeer(0x30E0);
    if (!pQuot)
    {
        BYTE byCount = (BYTE)m_mapQuotation.size();
        pMsg->WriteBytes(&byCount, 1);
        for (NPCQuotationMap::iterator it = m_mapQuotation.begin(); it != m_mapQuotation.end();
             ++it)
        {
            DWORD dwRefItemID = it->first;
            pMsg->WriteBytes(&dwRefItemID, 4);
            pMsg->WriteBytes(&it->second.dwPrice, 4);
        }
    }
    else
    {
        BYTE byCount = 1;
        pMsg->WriteBytes(&byCount, 1);
        pMsg->WriteBytes(&pQuot->pRecord->RefItemID, 4);
        pMsg->WriteBytes(&pQuot->dwPrice, 4);
    }
    pTarget->SendMsgToPeer(pMsg);
}

void CGObjNPCNPC::UpdateQuotationStock()
{
    for (NPCQuotationMap::iterator it = m_mapQuotation.begin(); it != m_mapQuotation.end();
         ++it)
    {
        NPC_ITEM_QUOTATION& quot = it->second;
        CInstanceQuot* pRecord = quot.pRecord;
        if (pRecord->CurStockAmount > pRecord->FluctuateAmount)
            pRecord->SetColumn(&InstanceQuotData::CurStockAmount,
                               pRecord->CurStockAmount - pRecord->FluctuateAmount);
        else
            pRecord->SetColumn(&InstanceQuotData::CurStockAmount, 0);

        if (quot.nLowerStock > quot.nUpperStock)
        {
            NetEngineLog(0x2000001, s_szClamp, (double)quot.nLowerStock,
                         (double)quot.nUpperStock, s_szNPCNPCFile, 1759);
            quot.pRecord->SetColumn(&InstanceQuotData::CurStockAmount, quot.nLowerStock);
        }

        int nStock = quot.pRecord->CurStockAmount;
        if (nStock < quot.nLowerStock)
            nStock = quot.nLowerStock;
        else if (nStock >= quot.nUpperStock)
            nStock = quot.nUpperStock;
        quot.pRecord->SetColumn(&InstanceQuotData::CurStockAmount, nStock);
    }
    UpdateAllQuotationPrices();
    SaveQuotations();
}

void CGObjNPCNPC::SaveQuotations()
{
    for (NPCQuotationMap::iterator it = m_mapQuotation.begin(); it != m_mapQuotation.end();
         ++it)
    {
        CInstanceQuot* pRecord = it->second.pRecord;
        if (!pRecord->m_qwDirty)
            continue;
        std::string strQuery;
        if (pRecord->BuildUpdate(strQuery, 2) == 1 && strQuery.size())  // sub_9742D0
            AQ_BrutalQuery::Post(strQuery);                             // sub_442120
    }
}

__int64 CGObjNPCNPC::CalcSellPrice(CGItem* pItem, CGObjChar* pSeller, int nCount,
                                   __int64* pnProfit, __int64* pnTax)
{
    if (!pItem)
        return 0;

    __int64 nGet = 0;
    *pnProfit = 0;
    if (pItem->IsSpecialty())
    {
        if (HasAvailableInteraction(13) == 1)
        {
            *pnProfit = NPCQuot_GetRefPriceOf(pItem, nCount);
            nGet = (__int64)((double)*pnProfit * 0.75);
        }
        else if (IsShopItem(pItem) == 1)
        {
            goto NormalPrice;
        }
        else
        {
            if (!GItem_IsCreatedBy(pSeller, pItem))
            {
                LogPrintf(0x2000000,
                          "Trying to sell stolen Item to special merchant! [CharName: %s, NPC: %d]",
                          pSeller->GetCharName(), GetRefObjID());
            }
            else
            {
                if (pSeller->IsPC())
                {
                    void* pTrijob = (BYTE*)pSeller + 0x1FB4;            // CGObjPC's trijob block
                    if (pTrijob && TrijobBlock_GetType(pTrijob) == 1)
                    {
                        TrijobBlock_SetTraderValue20(pTrijob, 0);
                        GObjPC_SendTrijobState(pSeller, 0x40);
                    }
                }
                NPC_ITEM_QUOTATION* pQuot = FindQuotation(pItem->GetRefObjID());
                if (!pQuot)
                {
                    LogPrintf(0x1000000, "CANNOT FIND QUOT DATA : (RefItemID %d)",
                              pItem->GetRefObjID());
                    goto NormalPrice;
                }
                InstanceQuot_SetCurStockAmount(pQuot->pRecord,
                                               pQuot->pRecord->CurStockAmount + nCount);
                if (pQuot->pRecord->CurStockAmount > pQuot->nUpperStock)
                    InstanceQuot_SetCurStockAmount(pQuot->pRecord, pQuot->nUpperStock);
                DWORD dwGet = pQuot->dwPrice * nCount;
                DWORD dwBase = pQuot->dwBasePrice * nCount;
                nGet = (unsigned __int64)dwGet;
                *pnProfit = (__int64)((unsigned __int64)dwGet - (unsigned __int64)dwBase);
                if (UpdateQuotationPrice(pQuot) == 1)
                    BroadcastQuotation(pQuot);
            }
        }
        // A stolen specialty gets nothing (the tax of 0 is still asked).
        if (*pnProfit < 0)
            *pnProfit = 0;
        *pnTax = GObj_GetFortressTax(this, GObjPC_GetGuildID((CGObjPC*)pSeller), nGet);
        return nGet - *pnTax;
    }

    if (pItem->IsEquip())
    {
        WORD wID = 0;
        WORD wHigh;
        DWORD dwValue;
        if (GItem_FindMagParam(pItem, 0x6E726570 /* 'nrep' */, &wHigh, &dwValue, NULL, &wID) != -1)
            return 1;
    }

NormalPrice:
    {
        const BYTE* pRef = NPCQuot_GetRef(pItem);
        if (!pRef)
            BSAssertFail();
        DWORD dwPrice = *(const DWORD*)(pRef + 0xB0) * nCount;
        __int64 nPrice = (unsigned __int64)dwPrice;
        *pnTax = GObj_GetFortressTax(this, GObjPC_GetGuildID((CGObjPC*)pSeller), nPrice);
        return nPrice - *pnTax;
    }
}
