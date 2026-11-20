// CGObjNPCNPC: the NPC parts of the player's requests (0x4C7A10 .. 0x4C8180, 0x4C90D0, 0x4C9110)
// and the talk helpers of GObjChar.h (0x4C93D0, 0x4C95C0).
#include "GameServer/GObjNPCNPC.h"

#include <set>
#include <stdlib.h>
#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/AQBase.h"
#include "GameServer/AQCharData.h"
#include "GameServer/AQSiege.h"
#include "GameServer/BuyBackList.h"
#include "GameServer/GCharAutoCommandActor.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameRefDataLookup.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GItem.h"
#include "GameServer/GItemEquip.h"
#include "GameServer/GItemExpendable.h"
#include "GameServer/GObj.h"
#include "GameServer/GObjSiegeStruct.h"
#include "GameServer/GStorage.h"
#include "GameServer/LogBuilder.h"
#include "GameServer/MapFind.h"

namespace
{
    const char s_szNPCNPCFile[] =
        "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GObjNPCNPC.cpp";

    inline __int64 NPCReq_GetGold(CGObjChar* pPC)
    {
        return ((CInstancePC*)pPC->m_pRecord)->RemainGold;
    }

    // The reference object of a record (record +0x18).
    inline const BYTE* NPCReq_GetRef(CGObj* pObj)
    {
        return *(const BYTE* const*)((const BYTE*)pObj->m_pRecord + 0x18);
    }
}

WORD CGObjNPCNPC::OnRepairRequest(CGObjChar* pPC, CMsg* pMsg)
{
    if (!HasAvailableInteraction(4))
    {
        pMsg->SkipRemaining();
        return 5;
    }
    if (NPCReq_GetGold(pPC) <= 0)
    {
        pMsg->SkipRemaining();
        return 0x1C07;
    }

    BYTE byKind;
    *pMsg >> byKind;                                // CMsg::Read_BYTE / sub_5217A0
    if (byKind == 1)
        return RepairItem(pPC, pMsg->ReadForwardOnly<BYTE>());
    if (byKind == 2)
    {
        int nCapacity = pPC->m_Inventory.m_nCapacity;
        for (int i = 0; i < nCapacity; ++i)
        {
            if (RepairItem(pPC, (BYTE)i) == 0x1C07)
                break;
        }
        return 1;
    }
    BSAssertFail();
    return 2;
}

WORD CGObjNPCNPC::RepairItem(CGObjChar* pPC, BYTE bySlot)
{
    if (NPCReq_GetGold(pPC) <= 0)
        return 0x1C07;
    CGItem* pItem = pPC->GetInventoryItem(bySlot);                      // slot 350
    if (!pItem)
        return 3;
    if (!pItem->CanRepair() || !pItem->IsEquip())
        return 0x1C11;
    if (pItem->IsAccessory() == 1 || pItem->IsJobEquip() == 1)
        return 1;

    __int64 nGold = NPCReq_GetGold(pPC);
    if (nGold <= 0)
        return 0x1C07;
    CGItemEquip* pEquip = (CGItemEquip*)pItem;
    DWORD dwRevive = 0;
    if (pEquip->m_bBroken == 1)
    {
        if (!pItem->CanRevive())
            return 0x1C12;
        const BYTE* pRef = NPCReq_GetRef(pItem);
        if (!pRef)
            BSAssertFail();
        dwRevive = *(const DWORD*)(pRef + 0xA8);
        if ((__int64)dwRevive > nGold)
            return 0x1C07;
        nGold -= dwRevive;
        if (nGold < 0)
            BSAssertFail();
    }

    int nRepair = 0;
    WORD wResult = 2;
    DWORD dwCost = pEquip->CalcRepair(nGold, &nRepair, &wResult);      // sub_496E60
    if (wResult != 1)
        return wResult;
    if (!nRepair)
    {
        if (!dwRevive)
            return 0x1C07;
        GObjPC_ApplyRepair(pPC, bySlot, 1, (__int64)dwRevive);          // sub_4E7210
    }
    else
    {
        // CLAMP(cost, 1, RemainGold).
        __int64 nTotal = (unsigned __int64)(DWORD)(dwCost + dwRevive);
        __int64 nMax = NPCReq_GetGold(pPC);
        if (nMax < 1)
        {
            NetEngineLog(0x2000001,
                         "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d",
                         1.0, (double)nMax, s_szNPCNPCFile, 1214);
            nTotal = 1;
            if (nTotal >= nMax)
                nTotal = nMax;
        }
        else if (nTotal < 1)
        {
            nTotal = 1;
        }
        else if (nTotal >= nMax)
        {
            nTotal = nMax;
        }
        GObjPC_ApplyRepair(pPC, bySlot, nRepair, nTotal);               // sub_4E7210
    }
    GItem_UseRepairCount(pItem);                                        // sub_491890
    return 1;
}

namespace
{
    // sub_4C7D20 / sub_4C7DA0: the storage load of the player for the NPC.
    WORD NPCReq_LoadStorage(CGObjNPCNPC* pNPC, CGObjChar* pPC, BYTE byInteraction, int nTarget)
    {
        if (!pNPC->HasAvailableInteraction(byInteraction))
            return 0x1C0F;
        if (!pPC || !pPC->GetID64())
            BSAssertFail();
        AQ_CharDataLoader* pJob = AQ_CharDataLoader::Alloc();           // sub_43D100
        DWORD dwCharID = (DWORD)pPC->GetID64();
        pJob->Init(pPC->GetJID(), dwCharID, nTarget, (DWORD)pNPC);      // sub_43D140
        return GameDBJob_Post(pJob, 0) ? 1 : 2;                         // sub_4E7350
    }
}

WORD CGObjNPCNPC::OnChestRequest(CGObjChar* pPC)
{
    return NPCReq_LoadStorage(this, pPC, 3, CHAR_STORAGE_CHEST);
}

WORD CGObjNPCNPC::OnAvatarStorageRequest(CGObjChar* pPC)
{
    return NPCReq_LoadStorage(this, pPC, 15, CHAR_STORAGE_AVATAR);
}

WORD CGObjNPCNPC::OnGachaRequest(CGObjChar* pPC, CMsg* pMsg)
{
    std::string strUnused;                          // constructed and destroyed, never used
    DWORD dwKey = pMsg->ReadForwardOnly<DWORD>();
    BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
    if (!HasAvailableInteraction(0x11))
        return 0x1C0F;
    if (!pPC || !pPC->GetID64())
        BSAssertFail();
    if ((int)bySlot >= pPC->m_Inventory.m_nSize)
        return 0x1806;
    if (!g_pGameReferenceData)
        BSAssertFail();
    const RefGachaNpcMapData* pEntry = MapFindValue(
        ((CReferenceData*)g_pGameReferenceData)->m_mapGachaNpcMap,
        (DWORD)GetRefObjID());                                          // sub_4CCB70
    if (!pEntry)
        return 0x1C0F;
    CGItem* pItem = pPC->m_Inventory.GetItem(bySlot);                   // sub_4B8000
    if (!pItem)
        return 0x1809;
    WORD wTypeID;
    if (!TypeID_Is3_3_14_1(pItem->GetTID(&wTypeID)))
        return 0x1806;
    if (GItem_GetRentState(pItem) != 1)
        return 0x183D;

    WORD wRoll = (WORD)(rand() % 10000);
    const BYTE* pReward = (const BYTE*)GameReferenceData_FindWinReward(
        GetSingleton_CGameReferenceData(), (DWORD)pEntry->SelectionGachaID, dwKey); // sub_4CC9D0
    if (!pReward)
        return 2;
    BOOL bWin = wRoll < *(const WORD*)(pReward + 0x0C);
    DWORD dwWinItemID = *(const DWORD*)(pReward + 8);
    if (!bWin)
    {
        WORD wLoseRoll = (WORD)(rand() % 10000);
        pReward = (const BYTE*)GameReferenceData_RollLoseReward(
            GetSingleton_CGameReferenceData(), (DWORD)pEntry->WasteGachaID, wLoseRoll);
        if (!pReward)                                                   // sub_4CC5D0
            return 2;
    }
    if (!GObjPC_ExchangeGachaItem(bWin, pPC, bySlot, *(const DWORD*)(pReward + 8),
                                  *(const WORD*)(pReward + 0x0E),
                                  (const RefGachaItemSetRow*)pReward))  // sub_4EDD20
        return 5;
    // BUG(GS-592): the log names the win reward's item even when a lose reward was given.
    GetSingleton_CLogBuilder()->LogItem(pPC, NULL, 0x70, bySlot, (BYTE)bWin,
                                        *(const WORD*)(pReward + 0x0E), dwWinItemID, NULL, NULL,
                                        0);
    return 1;
}

WORD CGObjNPCNPC::OnInteraction18Request(CGObjChar* pPC)
{
    if (!HasAvailableInteraction(18))
        return 0x1C0F;
    if (!pPC || !pPC->GetID64())
        BSAssertFail();
    return GObjPC_Sub4ED910(pPC) ? 1 : 5;
}

BOOL CGObjNPCNPC::OnStorageLoaded(AQ_CharDataLoader* pJob, CGObjChar* pPC)
{
    switch (pJob->m_nTarget)
    {
    case CHAR_STORAGE_CHEST:
        return GObjPC_OnChestLoaded(pPC, &pJob->m_Data);                // sub_4E1A30
    case CHAR_STORAGE_COS:
        return 1;
    case CHAR_STORAGE_AVATAR:
        return GObjPC_OnAvatarInventoryLoaded(pPC, &pJob->m_Data);      // sub_4E1AD0
    }
    BSAssertFail();
    return 0;
}

BOOL CGObjNPCNPC::CanTradeItem(CGItem* pItem)
{
    if (!HasAvailableInteraction(1))
        return 0;
    if (pItem->IsSpecialty() && !HasAvailableInteraction(12))
        return 0;
    return 1;
}

void CGObjNPCNPC::GetSpecialTradeQuestName(std::string* pstrName)
{
    pstrName->clear();
    const char* pszCodeName = GetCodeName();
    std::string strCode(pszCodeName, strlen(pszCodeName));
    if (strCode == "NPC_CH_SPECIAL2")
        pstrName->assign("QNO_TRADE_CH_SPECIAL2_1", 0x17);
    else if (strCode == "NPC_WC_SPECIAL2")
        pstrName->assign("QNO_TRADE_WC_SPECIAL2_1", 0x17);
    else if (strCode == "NPC_TK_SPECIAL")
        pstrName->assign("QNO_TRADE_TK_SPECIAL_1", 0x16);
    else if (strCode == "NPC_RM_SPECIAL")
        *pstrName = "QNO_TRADE_RM_SPECIAL_1";
    else if (strCode == "NPC_AM_SPECIAL")
        *pstrName = "QNO_TRADE_AM_SPECIAL_1";
}

// sub_4C93D0 (__stdcall NPC, player; CGObjChar::vf227): an NPC with interaction 0x17 (kind 0),
// 0x19 (1), 0x1A (2) or 0x1B (4) in a siege world keeps the interactions of this talk only when
// the player's guild passes the fortress checks; otherwise the set +0x1C78 is emptied.
void GObjNPC_PrepareTalk(CGObjChar* pNPC, CGObjChar* pPC)
{
    std::set<BYTE>& setInteraction = pNPC->m_setInteractionPerGObj;
    int nKind = 0;
    if (setInteraction.find(0x17) == setInteraction.end())
    {
        if (setInteraction.find(0x19) != setInteraction.end())
            nKind = 1;
        else if (setInteraction.find(0x1A) != setInteraction.end())
            nKind = 2;
        else if (setInteraction.find(0x1B) != setInteraction.end())
            nKind = 4;
        else
            return;
    }

    if (!g_pGameWorldMgr)
        BSAssertFail();
    GOBJ_POSITION pos;
    if (!GameWorldMgr_5F88F0(g_pGameWorldMgr, *(DWORD*)pNPC->GetWorldID(&pos)))  // sub_5F88F0
        return;
    if (!g_pGameWorldMgr)
        BSAssertFail();
    DWORD dwFortressID = GameWorldMgr_OnLoginInSiegeWorld(
        g_pGameWorldMgr, pPC->GetWorldID(&pos)->wGameWorldID);         // sub_5F8920

    BOOL bKeep;
    if (!nKind)
    {
        if (!g_pSiegeFortressMgr)
            BSAssertFail();
        DWORD dwGuildID = GObjPC_GetGuildID((CGObjPC*)pPC);
        if (SiegeFortressMgr_Sub6353F0(g_pSiegeFortressMgr, dwFortressID, dwGuildID))
            return;
        dwGuildID = GObjPC_GetGuildID((CGObjPC*)pPC);
        bKeep = SiegeFortressMgr_Sub635440(GetSingleton_CSiegeFortressMgr(), dwFortressID,
                                           dwGuildID);
    }
    else
    {
        if (!g_pSiegeFortressMgr)
            BSAssertFail();
        DWORD dwGuildID = GObjPC_GetGuildID((CGObjPC*)pPC);
        bKeep = SiegeFortressMgr_Sub6353F0(g_pSiegeFortressMgr, dwFortressID, dwGuildID)
                && SiegeFortressMgr_Sub6353C0(GetSingleton_CSiegeFortressMgr(), dwFortressID,
                                              nKind);
    }
    if (!bKeep)
        setInteraction.clear();
}

// sub_4C95C0 (NPC in eax, out pushed; CGObjChar::vf227): for interaction 0x1F the WORD of slot
// 405 of the fortress structure of the NPC's event zone (the zone of the reference string +0x48;
// its fortress by the world name +0x6C, its structure by the spot ID +0). FALSE without one;
// a missing zone is logged and asserted.
BOOL GObjNPC_Sub4C95C0(CGObjChar* pNPC, WORD* pwOut)
{
    std::set<BYTE>& setInteraction = pNPC->m_setInteractionPerGObj;
    if (setInteraction.find(0x1F) == setInteraction.end())
        return 0;
    const BYTE* pRef = NPCReq_GetRef(pNPC);
    if (!pRef)
        return 0;
    if (!g_pGameReferenceData)
        BSAssertFail();
    const std::string& strZone = *(const std::string*)(pRef + 0x48);
    const BYTE* pZone = GameReferenceData_FindEventZoneByName(g_pGameReferenceData, strZone);
    if (!pZone)
    {
        // BUG(GS-593): the three names are passed as std::string objects (bitwise copies) to
        // the %s of the format, not as character pointers.
        const std::string& strCodeName = *(const std::string*)(pRef + 0x10);
        LogPrintf(0x1000000,
                  "Siege Fortress Pulley CodeName is not registered!!. _RefObjCommon[CodeName = "
                  "%s, ObjCodeName = %s] exist, but _RefEventZone.ZoneName[%s] is not exist!",
                  strCodeName, strZone, strZone);
        BSAssertFail();
        return 0;
    }
    if (!g_pGameReferenceData)
        BSAssertFail();
    DWORD dwFortressID = GameReferenceData_FindFortressIDOfWorld(
        g_pGameReferenceData, *(const std::string*)(pZone + 0x6C));     // sub_4A21E0
    if (!g_pSiegeFortressMgr)
        BSAssertFail();
    CSiegeFortress* pFortress = SiegeFortressMgr_FindFortress(g_pSiegeFortressMgr, dwFortressID);
    if (!pFortress)
        return 0;
    CGObj* pStruct = SiegeFortress_FindStruct(pFortress, *(const DWORD*)pZone);  // sub_62A3F0
    if (!pStruct)
        return 0;
    *pwOut = ((CGObjSiegeStruct*)pStruct)->GetState();                // slot 405
    return 1;
}
