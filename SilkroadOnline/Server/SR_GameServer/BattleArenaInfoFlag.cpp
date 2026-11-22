#include "SR_GameServer/BattleArena.h"
#include "SR_GameServer/BattleArenaInfoPoint.h"

#include "BSLib/BSDebug.h"

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet (dword_C8258C)
#include "SR_GameServer/GameServerExtern.h"    // CMainProcess::SendToShardManager
#include <string.h>
#include <strsafe.h>
#include "SR_GameServer/GameTime.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/ByteStream.h"
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GObjExtern.h"          // GameReferenceData_GetLevelData
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/Game.h"                // CGame::m_mapPCByJID
#include "SR_GameServer/MapFind.h"             // MapFindValue
#include "SR_GameServer/GItemEquip.h"          // CGObjPC::IsInFreeBattleTeam
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjCOS.h"            // CGObjCOS::m_pOwner
#include "SR_GameServer/GObjChar.h"           // GObjPC_GetRide
#include "SR_GameServer/GObjPC.h"             // m_COSManager
#include "SR_GameServer/Region.h"              // CRegion
#include "SR_GameServer/MainProcess.h"         // GetSingleton_CMainProcess
#include "SR_GameServer/SiegeFortressMgr.h"
#include "SR_GameServer/BattleArenaInfoFlag.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"            // RefObjItem::SetID
#include "ServerCommon/ReferenceData.h"         // RefSetItemGroup, RefMagicOptGroupRow
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/InstanceItem.h"

namespace
{

const WORD MSG_SHARD_BATTLE_ARENA = 0x74D0;

// ---------------------------------------------------------------------------------------------
// CBattleArenaInfoPoint


const WORD MSG_BATTLE_ARENA_NOTIFY = 0x34D2;

// ---------------------------------------------------------------------------------------------
// Chunk 43


// The JID AreEnemies uses: a player's own, a COS's owner's (0 without owner), else 0.
DWORD ArenaJID(CGObjChar* pChar)
{
    if (GObj_Cast(pChar)->IsPC())
        return GObj_Cast(pChar)->GetJID();
    if (GObj_Cast(pChar)->IsCOS())
    {
        CGObjChar* pOwner = static_cast<CGObjCOS*>(pChar)->m_pOwner;
        if (pOwner)
            return GObj_Cast(pOwner)->GetJID();
    }
    return 0;
}

}  // namespace

// sub_6675C0
CBattleArenaInfo* CBattleArenaManager::FindArena(DWORD dwWorld)
{
    stdext::hash_map<DWORD, CBattleArenaInfo*>::iterator it = m_hmArena.find(dwWorld);
    if (it == m_hmArena.end())
        return NULL;
    return it->second;
}

// sub_668DE0 (manager in eax, world in esi)
void CBattleArenaManager::BeginPlay(DWORD dwWorld)
{
    LogPrintf(0x2000000, "Battle Arena Begin Play %d!!", dwWorld);
    // BUG(GS-2313): the arena is not checked before Set58: an unknown world writes through a
    // NULL arena (+0x58).
    CBattleArenaInfo* pArena = FindArena(dwWorld)->Set58(m_dw114);
    if (pArena)
        pArena->SendBeginPlay();
}

// sub_6676A0
DWORD CBattleArenaManager::GetTableValue(BYTE byRow, BYTE byColumn)
{
    return m_abTable[byRow][byColumn];
}

// sub_669440
BOOL CBattleArenaManager::IsRegistered(DWORD dwJID)
{
    return m_mapRegistered.find(dwJID) != m_mapRegistered.end();
}

// sub_6697F0: the bytes are taken before the message is allocated (IBSNet slot 18 with FALSE).
int CBattleArenaManager::SendRegistration(DWORD dwJID)
{
    std::map<DWORD, DWORD>::iterator it = m_mapRegistered.find(dwJID);
    if (it == m_mapRegistered.end())
        return 0;
    DWORD dwValue = it->second;
    BYTE byLow = (BYTE)dwValue;
    BYTE byHigh = (BYTE)(dwValue >> 16);
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(MSG_SHARD_BATTLE_ARENA);
    BYTE byTwo = 2;
    pMsg->WriteBytes(&byTwo, 1);
    pMsg->WriteBytes(&dwJID, 4);
    pMsg->WriteBytes(&byHigh, 1);
    pMsg->WriteBytes(&byLow, 1);
    CMainProcess::SendToShardManager(pMsg);
    return 1;
}

// sub_669DD0
WORD CBattleArenaManager::GetNPCFlags(CGObjChar* pPC, CGObjChar* pNPC)
{
    if (!pNPC || !pPC || !GObj_Cast(pNPC)->IsNPCNPC() || !GObj_Cast(pPC)->IsPC())
        return 0;
    if (!ShardInfo_IsBattleArenaEnabled(&GetSingleton_CMainProcess()->m_ShardInfo))
        return 0;
    if (!strstr(GObj_Cast(pNPC)->GetCodeName(), "NPC_BATTLE_ARENA_MANAGER"))
        return 0;
    DWORD dwJID = GObj_Cast(pPC)->GetJID();
    if (m_mapRegistered.find(dwJID) == m_mapRegistered.end())
        return 0x8000;
    return (WORD)(m_w10E | m_w10C);
}

// sub_667620
void CBattleArenaManager::ResetSlot(BYTE byRow, BYTE byColumn)
{
    int nIndex = byRow * 3 + byColumn;
    m_ab00[nIndex] = 0;
    m_adw68[nIndex] = (DWORD)-1;
}

// sub_669270
void BattleArena_SendNotify(CGObj* pPC, BYTE byValue)
{
    if (!pPC)
        return;
    CMsg* pMsg = pPC->AllocMsgForPeer(0x34D2);
    BYTE byFlag = 0xFF;
    pMsg->WriteBytes(&byFlag, 1);
    pMsg->WriteBytes(&byValue, 1);
    pPC->SendMsgToPeer(pMsg);
}

// sub_6692D0
void BattleArena_SendNotify2(CGObj* pPC, BYTE byValue1, BYTE byValue2)
{
    if (!pPC)
        return;
    CMsg* pMsg = pPC->AllocMsgForPeer(0x34D2);
    BYTE abHead[2] = { 0xFF, 0 };
    pMsg->WriteBytes(&abHead[0], 1);
    pMsg->WriteBytes(&abHead[1], 1);
    pMsg->WriteBytes(&byValue1, 1);
    pMsg->WriteBytes(&byValue2, 1);
    pPC->SendMsgToPeer(pMsg);
}

// sub_669070
void BattleArena_GiveReward(CGObj* pPC, CBattleArenaInfo* pArena, BYTE byResult, CMsg* pMsg)
{
    DWORD dwReward = 0;
    CGameReferenceData* pRef = GetSingleton_CGameReferenceData();
    const BYTE* pLevelData = GameReferenceData_GetLevelData(pRef, pPC->GetLevel());
    if (pLevelData)
    {
        // x87: the float rate times the unsigned GUST_Mob_Exp, stored with truncation as a
        // 64-bit integer whose low DWORD is the reward.
        float fRate = pArena->GetRate(byResult);
        double dExp = (double)*(const DWORD*)(pLevelData + 0x1C);     // GUST_Mob_Exp
        dwReward = (DWORD)(__int64)(fRate * dExp);
    }

    BYTE byCoins;
    if (byResult)
    {
        if (!pArena->m_byKind || pArena->m_byKind == 1)
            byCoins = 1;
        else
            byCoins = 2;
    }
    else if (!pArena->m_byKind || pArena->m_byKind == 1)
        byCoins = 5;
    else
        byCoins = 7;
    pMsg->WriteBytes(&byCoins, 1);
    pMsg->WriteBytes(&dwReward, 4);

    BYTE byLogged = byCoins;
    DWORD dwResult = 0;
    pPC->AddItem_EXT(0, "ITEM_ETC_ARENA_COIN", byCoins, &dwResult, 1, 0, 0, 0, 0, 1, 0, 0);
    if ((WORD)dwResult == 0x1807)
    {
        BattleArena_SendNotify(pPC, 0xF2);
        byLogged = 0;
    }
    pPC->OffsetExpPoint(0, 0, 0, (int)dwReward, 0, 0);

    char szDesc[0x200];
    StringCchPrintfA(szDesc, 0x200, "%d %d", byResult, byLogged);
    GetSingleton_CLogBuilder()->LogChar(szDesc, (CGObjPC*)pPC, 0xEF, 5, dwReward);
}

// sub_667B40
void CBattleArenaManager::OnMsgB4D0(CMsg* pMsg)
{
    BYTE byType = 0;
    *pMsg >> byType;
    if (byType == 1)
    {
        DWORD dwJID;
        BYTE byResult;
        *pMsg >> dwJID;
        *pMsg >> byResult;
        CGObjPC* pPC = MapFindValue(GetSingleton_CGame()->m_mapPCByJID, dwJID);
        BYTE byValue = 0;
        BYTE byValue2 = 0;
        if (!byResult)
        {
            *pMsg >> byValue;
            *pMsg >> byValue2;
            std::map<DWORD, DWORD>::iterator it = m_mapRegistered.find(dwJID);
            if (it != m_mapRegistered.end())
                BSAssertFail();
            m_mapRegistered.insert(std::map<DWORD, DWORD>::value_type(
                dwJID, byValue2 | ((DWORD)byValue << 16)));
        }
        if (!pPC)
            return;
        if (byResult)
        {
            BattleArena_SendNotify(GObj_Cast(pPC), byResult);
            return;
        }
        BattleArena_SendNotify2(GObj_Cast(pPC), byType, byValue);
        GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 0xEF, 1,
                                            byValue2 | ((DWORD)byValue << 16));
    }
    else if (byType == 2)
    {
        DWORD dwJID;
        BYTE byResult;
        *pMsg >> dwJID;
        *pMsg >> byResult;
        CGObjPC* pPC = MapFindValue(GetSingleton_CGame()->m_mapPCByJID, dwJID);
        BYTE byValue = 0;
        BYTE byValue2 = 0;
        if (!byResult)
        {
            *pMsg >> byValue;
            *pMsg >> byValue2;
            std::map<DWORD, DWORD>::iterator it = m_mapRegistered.find(dwJID);
            if (it == m_mapRegistered.end())
                BSAssertFail();
            else
                m_mapRegistered.erase(it);
        }
        if (!pPC)
            return;
        if (byResult)
        {
            BattleArena_SendNotify(GObj_Cast(pPC), byResult);
            return;
        }
        BattleArena_SendNotify2(GObj_Cast(pPC), byType, byValue);
        GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 0xEF, 2,
                                            byValue2 | ((DWORD)byValue << 16));
    }
}

// sub_668E20
void CBattleArenaManager::FinishArenas(BYTE byKind)
{
    for (int i = 0; i < 3; ++i)
    {
        m_ab00[(byKind + 4) * 3 + i] = 0;
        m_abTable[byKind][i] = 1;
    }
    m_dw114 = 0;

    for (stdext::hash_map<DWORD, CBattleArenaInfo*>::iterator it = m_hmArena.begin();
         it != m_hmArena.end(); ++it)
    {
        CBattleArenaInfo* pArena = it->second;
        if (!pArena)
            continue;
        pArena->FlushScore();
        BYTE byWinner = (BYTE)pArena->GetWinner();
        std::map<DWORD, BYTE>& mapTeam = pArena->m_mapTeamByJID;
        for (std::map<DWORD, BYTE>::iterator itJID = mapTeam.begin(); itJID != mapTeam.end();
             ++itJID)
        {
            CGObjPC* pPC = CGame::FindPCByJID(itJID->first);
            if (!pPC)
                continue;
            GOBJ_POSITION pos;
            DWORD dwWorldLayer = pArena->GetWorldLayer();
            if (*(DWORD*)GObj_Cast(pPC)->GetWorldID(&pos) != dwWorldLayer)
                continue;

            CMsg* pMsg = GObj_Cast(pPC)->AllocMsgForPeer(MSG_BATTLE_ARENA_NOTIFY);
            BYTE byValue = 9;
            pMsg->WriteBytes(&byValue, 1);
            pMsg->WriteBytes(&byKind, 1);
            GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 0xEF, 4, byKind);
            BYTE byTeam = pArena->GetTeam(GObj_Cast(pPC)->GetJID());
            if (byWinner == byTeam)
            {
                byValue = 1;
                pMsg->WriteBytes(&byValue, 1);
                BattleArena_GiveReward(GObj_Cast(pPC), pArena, 0, pMsg);
            }
            else if (byWinner == 0 || byWinner == 1)
            {
                byValue = 2;
                pMsg->WriteBytes(&byValue, 1);
                BattleArena_GiveReward(GObj_Cast(pPC), pArena, 1, pMsg);
            }
            else
            {
                byValue = 3;
                pMsg->WriteBytes(&byValue, 1);
                BattleArena_GiveReward(GObj_Cast(pPC), pArena, 2, pMsg);
            }
            GObj_Cast(pPC)->SendMsgToPeer(pMsg);
        }
    }
}

// sub_668080. g_pMap is only asserted (GetSingleton_CMap); the job state is asked again for
// every comparison of the kind 3.
BYTE CBattleArenaManager::CanJoin(DWORD dwJID, BYTE byKind)
{
    CGObjPC* pPC = CGame::FindPCByJID(dwJID);
    if (!pPC)
        return 9;
    CGObj* pObj = GObj_Cast(pPC);
    if (!pObj->IsPC())
        return 9;
    if (pObj->GetLifeState() != 1)
        return 9;
    if (pPC->IsInFreeBattleTeam())
        return 9;
    BYTE byState = pObj->m_pLifeState[6];
    if (byState == 7 || byState == 4 || byState == 6 || byState == 2
        || pPC->GetGuildByte44())
    {
        return 9;
    }
    GetSingleton_CMap();
    WORD wRegionID;
    wRegionID = *pObj->GetRegionID(&wRegionID);
    GOBJ_POSITION pos;
    CRegion* pRegion = (CRegion*)CMap::FindRegion((DWORD*)pObj->GetWorldID(&pos), wRegionID);
    if (!pRegion)
    {
        BSAssertFail();
        return 9;
    }
    if (((const BYTE*)pRegion->m_pRef)[2] == 1)
        return 9;
    BYTE byJobState = pObj->GetJobState();
    if (byKind == 3)
    {
        if (byJobState != 1 && pObj->GetJobState() != 3 && pObj->GetJobState() != 2)
            return 13;
    }
    else if (byJobState != 4)
    {
        return 13;
    }
    if (GObjPC_GetRide(pPC) || pPC->m_COSManager.GetCart())
        return 9;
    return pObj->QB_IsBlocked(0x40000) != 1 ? 0 : 9;
}

// sub_667E60. The JIDs are read while 4 bytes are left; the second byte of the request is sent
// back as it is.
void CBattleArenaManager::OnJoinCheckReq(CMsg* pMsg)
{
    BYTE byKind;
    BYTE byValue;
    *pMsg >> byKind;
    *pMsg >> byValue;
    CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
    pOut->SetOpcode(0xB4D1);
    pOut->WriteBytes(&byKind, 1);
    pOut->WriteBytes(&byValue, 1);
    while (pMsg->GetUnreadSize() >= 4)
    {
        DWORD dwJID;
        *pMsg >> dwJID;
        CGObjPC* pPC = CGame::FindPCByJID(dwJID);
        BYTE byResult;
        if (pPC)
        {
            byResult = CanJoin(dwJID, byKind);
            pOut->WriteBytes(&dwJID, 4);
            pOut->WriteBytes(&byResult, 1);
            byResult = GObj_Cast(pPC)->GetMaxLevel();
        }
        else
        {
            BYTE byOffline = 3;
            byResult = 0;
            pOut->WriteBytes(&dwJID, 4);
            pOut->WriteBytes(&byOffline, 1);
        }
        pOut->WriteBytes(&byResult, 1);
    }
    CMainProcess::SendToShardManager(pOut);
}

// sub_6685E0. The table entry is [kind][type] (sub_667620 resets the same slot).
void CBattleArenaManager::CreateArena(CMsg* pMsg)
{
    WORD w2E;
    WORD w2C;
    BYTE byKind;
    BYTE byType;
    *pMsg >> w2E;
    *pMsg >> w2C;
    *pMsg >> byKind;
    *pMsg >> byType;
    CBattleArenaInfo* pArena;
    switch (byType)
    {
    case 0:
        pArena = new CBattleArenaInfoOccupy;
        break;
    case 1:
        pArena = new CBattleArenaInfoPoint;
        break;
    case 2:
        pArena = new CBattleArenaInfoFlag;
        break;
    default:
        BSAssertFail();
        return;
    }
    pArena->SetWorld(w2C, w2E);
    pArena->SetKind(byKind, byType);
    m_abTable[byKind][byType] = 0;
    ResetSlot(byKind, byType);
    m_hmArena.insert(stdext::hash_map<DWORD, CBattleArenaInfo*>::value_type(
        pArena->GetWorldLayer(), pArena));
}

// sub_6687B0
void CBattleArenaManager::AddArenaMember(CMsg* pMsg)
{
    WORD awWorldLayer[2] = { 1, 1 };
    DWORD dwJID;
    *pMsg >> awWorldLayer[0];
    *pMsg >> awWorldLayer[1];
    *pMsg >> dwJID;
    CBattleArenaInfo* pArena = FindArena(MAKELONG(awWorldLayer[0], awWorldLayer[1]));
    if (pArena)
        pArena->AddMember(dwJID);
}

// sub_668A70
void CBattleArenaManager::SetArenaLevel(CMsg* pMsg)
{
    BYTE byLevel = 0;
    WORD awWorldLayer[2] = { 1, 1 };
    *pMsg >> awWorldLayer[0];
    *pMsg >> awWorldLayer[1];
    *pMsg >> byLevel;
    LogPrintf(0, "BattleArena : Level Info %d, LV %d", awWorldLayer[0], byLevel);
    CBattleArenaInfo* pArena = FindArena(MAKELONG(awWorldLayer[0], awWorldLayer[1]));
    if (pArena)
        pArena->SetTeamAndInitialize(byLevel);
    else
        BSAssertFail();
}

// sub_669C80
BOOL CBattleArenaManager::AreEnemies(CGObjChar* pOwner, CGObjChar* pCaster)
{
    GOBJ_POSITION posCaster;
    GOBJ_POSITION posOwner;
    if (*(DWORD*)GObj_Cast(pCaster)->GetWorldID(&posCaster)
        != *(DWORD*)GObj_Cast(pOwner)->GetWorldID(&posOwner))
        return 0;
    CBattleArenaInfo* pArena = FindArena(*(DWORD*)GObj_Cast(pCaster)->GetWorldID(&posCaster));
    if (!pArena || (GObj_Cast(pCaster)->IsMonster() && GObj_Cast(pOwner)->IsMonster()))
        return 0;
    if (GObj_Cast(pCaster)->IsMonster() || GObj_Cast(pOwner)->IsMonster())
        return 1;
    DWORD dwCasterJID = ArenaJID(pCaster);
    DWORD dwOwnerJID = ArenaJID(pOwner);
    if (!dwCasterJID || !dwOwnerJID)
        return 0;
    BYTE byOwnerTeam = pArena->GetTeam(dwOwnerJID);
    return pArena->GetTeam(dwCasterJID) != byOwnerTeam;
}

// sub_669F00
BOOL CBattleArenaManager::WriteToStream(CGObjPC* pPC, CByteStream* pStream)
{
    if (!pPC)
        return 0;
    GOBJ_POSITION pos;
    GObj_Cast(pPC)->GetWorldID(&pos);
    CBattleArenaInfo* pArena = FindArena(*(DWORD*)&pos);
    if (!pArena)
        return 0;
    pStream->Write<BYTE>(pArena->GetTeam(GObj_Cast(pPC)->GetJID()));
    return 1;
}

// sub_669F70
BOOL BattleArena_HasGameWorld(DWORD dwWorldID)
{
    return GetSingleton_CGameWorldMgr()->HasWorld48((WORD)dwWorldID) != 0;
}

// ---------------------------------------------------------------------------------------------
// CSetMagicOptionOP (chunk 52)

CChunkAllocatorST<CSetMagicOptionOP> CSetMagicOptionOP::s_Pool(NULL, 0, 500, "CSetMagicOptionOP");

namespace
{

// The game server's reference data is laid out as CReferenceData (asserted like
// GetSingleton_CGameReferenceData).
inline CReferenceData* SetMagicOption_GetRefData()
{
    return reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData());
}

// The SetID of the reference object of an item (RefObjItem +0x1AC).
inline DWORD SetMagicOption_GetSetID(CGItem* pItem)
{
    return (DWORD)static_cast<const RefObjItem*>(pItem->GetRecord()->m_pRefObj)->SetID;
}

}  // namespace

// CSetMagicOptionOP::vf09: a block that is not taken is logged and asserted; else slot 1 runs
// after the flag is cleared and the block goes back to the pool.
void CSetMagicOptionOP::Delete()
{
    if (!m_bInUse)
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
                  "CSetMagicOptionOP");
        BSAssertFail();
        return;
    }
    m_bInUse = 0;
    Reset();
    s_Pool.Free(this);
}

// sub_66C3D0
DWORD CSetMagicOptionOP::GetSetMaskBit(BYTE byCount)
{
    if (byCount < 2)
        return 0;
    DWORD dwBit = 1;
    if (byCount > 2)
    {
        int nCount = (BYTE)(byCount - 2);
        do
        {
            dwBit *= 2;
            --nCount;
        }
        while (nCount);
    }
    return dwBit;
}

// CSetMagicOptionOP::vf00: the inventory of the owner (its address tested against NULL) gives
// its 13 equipment slots to slot 6. eax is not used by the callers.
void CSetMagicOptionOP::Init(CGObjPC* pOwner)
{
    CGStorage* pInventory = &pOwner->m_Inventory;
    if (!pInventory)
    {
        LogPrintf(0x2000001, "## %s %d ## Invalid data is used!", "CSetMagicOptionOP::Init", 278);
        return;
    }
    for (int i = 0; i < 13; ++i)
    {
        CGItem* pItem = pInventory->GetItem(i);
        if (pItem && GObj_Cast(pItem)->IsEquip())
            PutOnTheBindingItem(pOwner, pItem);
    }
}

// CSetMagicOptionOP::vf04
BYTE CSetMagicOptionOP::AddBindingOption(DWORD /*dwArg1*/, DWORD /*dwArg2*/)
{
    LogPrintf(0x2000001, "## Illegal ## CSetMagicOptionOP::AddBindingOption Entered!");
    BSAssertFail();
    return 0;
}

// CSetMagicOptionOP::vf05
BYTE CSetMagicOptionOP::RemoveBindingOption(DWORD /*dwArg1*/, DWORD /*dwArg2*/, DWORD /*dwArg3*/)
{
    LogPrintf(0x2000001, "## Illegal ## CSetMagicOptionOP::RemoveBindingOption Entered!");
    BSAssertFail();
    return 0;
}

// CSetMagicOptionOP::vf07: an item of a set that is not counted is logged.
void CSetMagicOptionOP::PutoutTheBindingItem(CGObjPC* /*pOwner*/, CGItem* pItem)
{
    if (!pItem->IsSetItem())
        return;
    DWORD dwSetID = SetMagicOption_GetSetID(pItem);
    SetStatusMap::iterator it = m_mapStatus.find(dwSetID);
    if (it == m_mapStatus.end())
    {
        LogPrintf(0x2000001, "## %s %d ## Invalid data is used! [SetID:%d]",
                  "CSetMagicOptionOP::PutoutTheBindingItem", 373, dwSetID);
        return;
    }
    --it->second.m_byCount;
    it->second.m_bDirty = 1;
    if (!it->second.m_byCount)
        m_mapStatus.erase(it);
}

// CSetMagicOptionOP::vf06: a new set starts with the count 1.
void CSetMagicOptionOP::PutOnTheBindingItem(CGObjPC* /*pOwner*/, CGItem* pItem)
{
    if (!pItem->IsSetItem())
        return;
    DWORD dwSetID = SetMagicOption_GetSetID(pItem);
    SetStatusMap::iterator it = m_mapStatus.find(dwSetID);
    if (it == m_mapStatus.end())
    {
        m_mapStatus.insert(std::make_pair(dwSetID, CSetOptionStatus()));
        return;
    }
    ++it->second.m_byCount;
    it->second.m_bDirty = 1;
}

// CSetMagicOptionOP::vf01
void CSetMagicOptionOP::Reset()
{
    m_mapStatus.clear();
}

// sub_66C360
WORD CSetMagicOptionOP::GetSetMagicOptGroup(DWORD dwSetID, BYTE byCount, DWORD* pdwGroup)
{
    DWORD dwMask = GetSetMaskBit(byCount);
    if (dwMask)
    {
        RefSetItemGroup* pGroup =
            MapFindValue(SetMagicOption_GetRefData()->m_mapSetItemGroup, dwSetID);
        if (!pGroup)
        {
            LogPrintf(0x2000001, "This SetID[%d] is not registered in _RefSetItemGroup table!!",
                      dwSetID);
            BSAssertFail();
            return 2;
        }
        *pdwGroup = pGroup->GetMagicOptGroup(dwMask);
    }
    return 1;
}

// sub_66C6F0: the SetID is the key of the entries (the set item option level gets the value 0;
// sub_4AB370 only reads al).
void CSetMagicOptionOP::RemoveSetOptions(CGObjPC* pOwner, DWORD dwSetID)
{
    pOwner->ApplySetItemOptLevel2ThisGroup(0, (void*)(DWORD_PTR)dwSetID);
    pOwner->m_Param.RemoveFromAllAndNotify(dwSetID);
    pOwner->m_SkillBlock.RemoveItemResists((CGItem*)(DWORD_PTR)dwSetID);
}

// CSetMagicOptionOP::vf03: every changed set gets the group of its count; a new group takes the
// options of the old one off and puts its magic options (type 2 rows) on through the item, with
// the SetID as the source. The group variable is set once before the loop: a set whose count
// gives no mask bit keeps the group of the set before it.
WORD CSetMagicOptionOP::Apply(CGObjPC* pOwner, CGItem* pItem)
{
    DWORD dwGroup = 0;
    for (SetStatusMap::iterator it = m_mapStatus.begin(); it != m_mapStatus.end(); ++it)
    {
        CSetOptionStatus& status = it->second;
        if (!status.m_bDirty)
            continue;
        // BUG(GS-2230): below two items dwGroup is not written and keeps the group of the set
        // before it.
        if (GetSetMagicOptGroup(it->first, status.m_byCount, &dwGroup) != 1)
            continue;
        BOOL bChanged = dwGroup != status.m_dwMagicOptGroup;
        if (bChanged == 1)
            status.m_dwMagicOptGroup = dwGroup;
        status.m_bDirty = 0;
        if (!bChanged)
            continue;
        RemoveSetOptions(pOwner, it->first);
        if (!dwGroup)
            continue;
        CReferenceData::RefMagicOptGroupVector vecRow;
        if (!SetMagicOption_GetRefData()->GetMagicOptGroup(dwGroup, vecRow))
        {
            LogPrintf(0x2000000, "Invalid Set ID is used!! [SetID:%d] [MagicOptGroupID:%d]",
                      it->first, dwGroup);
            BSAssertFail();
            continue;
        }
        for (size_t i = 0; i < vecRow.size(); ++i)
        {
            RefMagicOptGroupRow* pRow = vecRow.at(i);
            if (pRow->Type != 2)
                continue;
            std::map<WORD, RefMagicOptLevel*>& mapLevel =
                SetMagicOption_GetRefData()->m_MagicOpt.m_mapMagicOptLevel;
            std::map<WORD, RefMagicOptLevel*>::iterator itLevel =
                mapLevel.lower_bound((WORD)pRow->MagicOptID);
            if (itLevel == mapLevel.end() || !itLevel->second->pDesc)
            {
                LogPrintf(0x2000001, "Magic option ID = %d is not exist!!", pRow->MagicOptID);
                BSAssertFail();
                return 0x1811;
            }
            ((CGItemEquip*)pItem)->ApplyMagicOptParam(itLevel->second->pDesc->m_dwCode,
                                                      (int)pRow->CustomValue, pRow->MLevel,
                                                      (void*)(DWORD_PTR)it->first);
        }
    }
    return 1;
}
