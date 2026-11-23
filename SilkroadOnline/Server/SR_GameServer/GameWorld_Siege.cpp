#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GameWorld_Siege.h"

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AgentMsg.h"
#include "SR_GameServer/AsyncJobMgr.h"          // AJ_POINT_RECORD
#include "SR_GameServer/EventArg.h"             // CGameWorldMgr, CGameWorldLayer
#include "SR_GameServer/GameServerExtern.h"     // GetSingleton_CGameReferenceData
#include "SR_GameServer/GameWorldExtern.h"      // GameReferenceData_PickFortressStruct
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_COSManager.h"   // m_pRide, GetCart
#include "SR_GameServer/TJ_PenaltyKeeper.h"      // g_pRocTopManager
#include "SR_GameServer/GObjRelationMgr.h"      // GameMsg_Alloc
#include "SR_GameServer/Guild.h"
#include "SR_GameServer/SiegeFortressCommon.h"

// GameWorldSiege.cpp: the members of CGameWorld_Siege (GameWorld.h) ported so far.

namespace
{

// 0xD0B3D8: the agent message of the structure info (slot 37).
CAgentMsg s_SiegeAgentMsg;

// The guild of the player is one of the war (the fortress's guild map; an inlined find).
BOOL IsWarGuild(CSiegeFortress* pFortress, CGObjPC* pPC)
{
    std::map<DWORD, void*>& mapGuild = pFortress->GetGuildMap88();
    return mapGuild.find(pPC->GetGuildID()) != mapGuild.end();
}

const AJ_POINT_RECORD* PickFortressStruct(WORD wValue, BYTE byMode, DWORD dwFortressID)
{
    return reinterpret_cast<const AJ_POINT_RECORD*>(GameReferenceData_PickFortressStruct(
        GetSingleton_CGameReferenceData(), wValue, byMode, dwFortressID));
}

}  // namespace

// GetTickCount_wrap_7 (0x600D70)
DWORD CGameWorld_Siege::ResetTimers()
{
    for (int i = 0; i < 6; ++i)
    {
        m_aTimer[i].bSet = 0;
        m_aTimer[i].dwTick = 0;
    }
    DWORD dwTick = GetTickCount();
    m_aTimer[0].bSet = 1;
    m_aTimer[0].dwTick = dwTick;
    return dwTick;
}

// ---------------------------------------------------------------------------------------------
// Chunk 50

// sub_600D20
CGameWorld_Siege::~CGameWorld_Siege()
{
}

// CGameWorld_Siege::vf10
int CGameWorld_Siege::Slot10(const WORD* pwWorldID, WORD wKind, DWORD a3, DWORD a4)
{
    if (*pwWorldID != (WORD)m_pRef->ID)
        BSAssertFail();
    switch ((short)wKind)
    {
    case 0:
        return Slot11(pwWorldID, a3, a4);
    case 1:
        return Slot12(pwWorldID, a3, a4);
    case 2:
        return Slot55(pwWorldID, a3, a4);
    case 3:
        return Slot56(pwWorldID, a3, a4);
    case 4:
        return Slot57(pwWorldID, a3, a4);
    case 5:
        return Slot58(pwWorldID, a3, a4);
    default:
        return BSAssertFail();
    }
}

// CGameWorld_Siege::vf28
float CGameWorld_Siege::Slot28()
{
    return 11.0f;
}

// CGameWorld_Siege::vf32
int CGameWorld_Siege::Slot32()
{
    CSiegeFortress* pFortress = m_pFortress;
    if (!pFortress)
        return 0;
    return (int)pFortress->GetFortressID();
}

// CGameWorld_Siege::vf36
BOOL CGameWorld_Siege::GetReturnPoint(CGObjPC* pPC, WORD* pwWorld, WORD* pwRegion, Vector3* pPos)
{
    CSiegeFortress* pFortress = GetFortress();
    if (!pFortress)
    {
        BSAssertFail();
        return FALSE;
    }
    DWORD dwGuildID = pPC->GetGuildID();
    if (dwGuildID)
    {
        const AJ_POINT_RECORD* pPoint = NULL;
        BOOL bPoint = FALSE;
        if (pFortress->GetOwnerGuild() && pFortress->GetOwnerGuild()->GetID() == dwGuildID)
        {
            GOBJ_POSITION pos;
            WORD wWorldID = pPC->GetWorldID(&pos)->wGameWorldID;
            pPoint = PickFortressStruct(wWorldID, 2, 0);
            bPoint = TRUE;
        }
        else if (pFortress->IsAllianceGuild(pPC->GetGuildID()))
        {
            CGameReferenceData* pRef = GetSingleton_CGameReferenceData();
            GOBJ_POSITION pos;
            WORD wWorldID = pPC->GetWorldID(&pos)->wGameWorldID;
            pPoint = reinterpret_cast<const AJ_POINT_RECORD*>(
                GameReferenceData_PickFortressStruct(pRef, wWorldID, 1, 0));
            bPoint = TRUE;
        }
        if (bPoint)
        {
            if (!pPoint)
            {
                BSAssertFail();
                return FALSE;
            }
            pPoint->Get48(pPos, pwRegion, pwWorld);
            return TRUE;
        }
        if (pFortress->GetStructTeleportPos(pPC->GetGuildID(), pwWorld, pwRegion, pPos))
            return TRUE;
    }
    if (GetDefaultReturnPoint(pwWorld, pwRegion, pPos))
        return TRUE;
    BSAssertFail();
    LogPrintf(0x2000001, "Failed to GetTeleportFortressGatePos. Fortress ID : %d", Slot32());
    return FALSE;
}

// CGameWorld_Siege::vf37
int CGameWorld_Siege::Slot37()
{
    CSiegeFortress* pFortress = GetFortress();
    if (!pFortress)
        return 0;
    CGameWorldLayer* pLayer = m_vecLayer.at(1);
    // eax: the layer count left by the checked index (the callers ignore it).
    if (!pLayer || pLayer->GetUsers()->empty())
        return (int)m_vecLayer.size();
    s_SiegeAgentMsg.Reset();
    int nCount = 0;
    CMsg* pMsg = GameMsg_Alloc(0x385F);
    pFortress->WriteStructInfo(pMsg);
    GObjUserMap* pUsers = pLayer->GetUsers();
    for (GObjUserMap::iterator it = pUsers->begin(); it != pUsers->end(); ++it)
    {
        CGObj* pObj = it->second;
        if (!pObj || !pObj->IsPC())
            continue;
        CGObjPC* pPC = static_cast<CGObjPC*>(pObj);
        if (pPC->GetClientContext())
        {
            s_SiegeAgentMsg.AddTargetClient(pPC->GetClientContext());
            ++nCount;
        }
        else
        {
            LogPrintf(0x2000001,
                "CGameWorldSiege::SendMsgSiegeStructAllInfoForSiegeUser() - Cant get client "
                "context from PC!!!");
        }
    }
    if (nCount > 0)
        s_SiegeAgentMsg.Send(pMsg);
    pMsg->SkipRemaining();
    return (int)g_pBSNet->ReleaseMsg(pMsg);
}

// CGameWorld_Siege::vf38
void CGameWorld_Siege::Slot38(DWORD dwPC)
{
    CGObjPC* pPC = (CGObjPC*)(DWORD_PTR)dwPC;
    CSiegeFortress* pFortress = GetFortress();
    if (!pFortress)
    {
        BSAssertFail();
        return;
    }
    CMsg* pMsg = pPC->AllocMsgForPeer(0x385F);
    pFortress->WriteStructInfo(pMsg);
    pPC->SendMsgToPeer(pMsg);
}

// CGameWorld_Siege::vf39 / vf40: the players of layer 1 in the war; *pnUsers the object count.
static int SiegeWorld_CountWarPlayers(CGameWorld_Siege* pWorld, int* pnUsers)
{
    CGameWorldLayer* pLayer = pWorld->m_vecLayer.at(1);
    CSiegeFortress* pFortress = NULL;
    if (!pLayer || !(pFortress = pWorld->GetFortress()))
    {
        BSAssertFail();
        return -1;
    }
    int nCount = 0;
    GObjUserMap* pUsers = pLayer->GetUsers();
    for (GObjUserMap::iterator it = pUsers->begin(); it != pUsers->end(); ++it)
    {
        CGObj* pObj = it->second;
        if (!pObj)
        {
            BSAssertFail();
            return -1;
        }
        if (pObj->IsPC() && IsWarGuild(pFortress, static_cast<CGObjPC*>(pObj)))
            ++nCount;
    }
    *pnUsers = (int)pUsers->size();
    return nCount;
}

int CGameWorld_Siege::Slot39()
{
    int nUsers;
    int nCount = SiegeWorld_CountWarPlayers(this, &nUsers);
    return nCount < 0 ? 0 : nCount;
}

int CGameWorld_Siege::Slot40()
{
    int nUsers;
    int nCount = SiegeWorld_CountWarPlayers(this, &nUsers);
    return nCount < 0 ? 0 : nUsers - nCount;
}

// CGameWorld_Siege::vf41
int CGameWorld_Siege::Slot41()
{
    return (int)m_dw84;
}

// CGameWorld_Siege::vf42
int CGameWorld_Siege::Slot42()
{
    return (int)m_dw88;
}

// CGameWorld_Siege::vf43
int CGameWorld_Siege::GetFortressGatePos(WORD* pwWorld, WORD* pwRegion, Vector3* pPos)
{
    CSiegeFortress* pFortress = GetFortress();
    if (pFortress)
    {
        DWORD dwPointID = pFortress->GetGatePointID();
        const AJ_POINT_RECORD* pPoint = (const AJ_POINT_RECORD*)DwordPtrMap_Find(
            (DwordPtrMap*)((BYTE*)GetSingleton_CGameReferenceData() + 0xB8), dwPointID);
        if (pPoint)
        {
            pPoint->Get48(pPos, pwRegion, pwWorld);
            return 1;
        }
    }
    BSAssertFail();
    return 0;
}

// CGameWorld_Siege::vf44
int CGameWorld_Siege::Slot44()
{
    return Slot45() == 0;
}

// CGameWorld_Siege::vf55
int CGameWorld_Siege::Slot55(const WORD* /*pwWorldID*/, DWORD /*a2*/, DWORD /*a3*/)
{
    return Slot61(0);
}

// CGameWorld_Siege::vf56
int CGameWorld_Siege::Slot56(const WORD* /*pwWorldID*/, DWORD /*a2*/, DWORD /*a3*/)
{
    return Slot61(2);
}

// CGameWorld_Siege::vf57
int CGameWorld_Siege::Slot57(const WORD* /*pwWorldID*/, DWORD /*a2*/, DWORD /*a3*/)
{
    SetDword8C(180);
    DWORD dwTick = GetTickCount();
    m_aTimer[5].bSet = 1;
    m_aTimer[5].dwTick = dwTick;
    CMsg* pMsg = GameMsg_Alloc(0x385F);
    BYTE byKind = 10;
    DWORD dwFortressID = m_pFortress->GetFortressID();
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&dwFortressID, 4);
    return SendToInstance(1, pMsg);
}

// CGameWorld_Siege::vf58
int CGameWorld_Siege::Slot58(const WORD* /*pwWorldID*/, DWORD /*a2*/, DWORD /*a3*/)
{
    return Slot61(1);
}

// CGameWorld_Siege::vf59
CSiegeFortress* CGameWorld_Siege::SetFortress(CSiegeFortress* pFortress)
{
    m_pFortress = pFortress;
    return pFortress;
}

// CGameWorld_Siege::vf60
CSiegeFortress* CGameWorld_Siege::GetFortress()
{
    return m_pFortress;
}

// CGameWorld_Siege::vf61
int CGameWorld_Siege::Slot61(DWORD dwKind)
{
    if (dwKind == 0)
    {
        m_aTimer[1].dwTick = GetTickCount();
        m_aTimer[1].bSet = 1;
        return 1;
    }
    if (dwKind == 1)
    {
        DWORD dwTick = GetTickCount();
        m_aTimer[3].bSet = 1;
        m_aTimer[3].dwTick = dwTick;
        StartSiege();
        return 1;
    }
    if (dwKind == 2)
    {
        m_aTimer[2].dwTick = GetTickCount();
        m_aTimer[2].bSet = 1;
    }
    else
    {
        BSAssertFail();
    }
    return 1;
}

// CGameWorld_Siege::SetField_0x88
CGameWorld_Siege* CGameWorld_Siege::SetDword88(DWORD dwValue)
{
    m_dw88 = dwValue;
    return this;
}

// CGameWorld_Siege::SetField_0x8C
CGameWorld_Siege* CGameWorld_Siege::SetDword8C(DWORD dwValue)
{
    m_dw8C = dwValue;
    return this;
}

// sub_601400
int CGameWorld_Siege::StartSiege()
{
    CGameWorldLayer* pLayer = m_vecLayer.at(1);
    CSiegeFortress* pFortress = NULL;
    if (!pLayer || !(pFortress = GetFortress()))
    {
        BSAssertFail();
        return 0;
    }
    m_dw84 = 0;
    SetDword88(300);
    std::map<DWORD, void*>& mapGuild = pFortress->GetGuildMap88();
    for (std::map<DWORD, void*>::iterator it = mapGuild.begin(); it != mapGuild.end(); ++it)
        GetSingleton_CGameWorldMgr()->SendFortressGuildInfo(0x10001, it->first);
    GObjUserMap* pUsers = pLayer->GetUsers();
    for (GObjUserMap::iterator it = pUsers->begin(); it != pUsers->end(); ++it)
    {
        CGObj* pObj = it->second;
        if (!pObj)
        {
            BSAssertFail();
            continue;
        }
        if (!pObj->IsPC())
            continue;
        CGObjPC* pPC = static_cast<CGObjPC*>(pObj);
        if (!IsWarGuild(pFortress, pPC))
        {
            pPC->SendFortressGuildInfo();
            pPC->SendFortressInfoB((DWORD)Slot32());
            continue;
        }
        DWORD dwWorldLayer = 0x10001;
        CGameReferenceData* pRef = GetSingleton_CGameReferenceData();
        const AJ_POINT_RECORD* pPoint = reinterpret_cast<const AJ_POINT_RECORD*>(
            GameReferenceData_PickFortressStruct(pRef, 1, 1, (DWORD)Slot32()));
        if (!pPoint)
        {
            BSAssertFail();
            continue;
        }
        Vector3 vPos;
        WORD wRegion = 0;
        WORD wWorld = 1;
        pPoint->Get48(&vPos, &wRegion, &wWorld);
        pPC->MoveTo(&dwWorldLayer, wRegion, vPos.x, vPos.y, vPos.z, 2);
    }
    return 1;
}

// sub_601C90
int CGameWorld_Siege::GetDefaultReturnPoint(WORD* pwWorld, WORD* pwRegion, Vector3* pPos)
{
    CGameReferenceData* pRef = GetSingleton_CGameReferenceData();
    const AJ_POINT_RECORD* pPoint = reinterpret_cast<const AJ_POINT_RECORD*>(
        GameReferenceData_PickFortressStruct(pRef, 1, 1, (DWORD)Slot32()));
    if (!pPoint)
        return 0;
    pPoint->Get48(pPos, pwRegion, pwWorld);
    return 1;
}

// ---------------------------------------------------------------------------------------------
// CGameWorld_RocFront (chunk 80)

// sub_5EE6B0 (shared with CGameWorld_RocTop::Slot10)
int CGameWorld_RocFront::Slot10(const WORD* pwWorldID, WORD /*wKind*/, DWORD /*a3*/,
                                DWORD /*a4*/)
{
    if ((DWORD)*pwWorldID != (DWORD)m_pRef->ID)
    {
        BSAssertFail();
        return 0;
    }
    return (int)(INT_PTR)m_pRef;
}

// CGameWorld_RocFront::vf13
CGameWorldLayer* CGameWorld_RocFront::CreateLayer(DWORD dwInstanceID, WORD wLayerID,
                                                  const DWORD* pdw14,
                                                  const sGameWorldCreateParam* pParam,
                                                  BYTE* pbyResult)
{
    CGameWorldLayer* pLayer =
        CGameWorld::CreateLayer(dwInstanceID, wLayerID, pdw14, pParam, pbyResult);
    if (!pLayer)
        return pLayer;
    pLayer->GetEventHandlers()->AddHandler(
        2, 19, new ROCFRONT_WORLD_EVENT_HANDLERS::OnUpdate_InitialSpawn, NULL);
    pLayer->GetEventHandlers()->AddHandler(
        2, 19, new ROCFRONT_WORLD_EVENT_HANDLERS::OnUpdate, NULL);
    return pLayer;
}

// CGameWorld_RocFront::vf14
BYTE CGameWorld_RocFront::OnObjectEnter(WORD wLayerID, CGObj* pObj)
{
    BYTE byResult = CGameWorld::OnObjectEnter(wLayerID, pObj);
    if (!pObj->GetEventHandlers())
    {
        BSAssertFail();
        return byResult;
    }
    pObj->IsMonster();
    if (pObj->IsPC())
        pObj->IsPC();
    return byResult;
}

// CGameWorld_RocFront::vf15
BYTE CGameWorld_RocFront::OnPCLeave(CGObjPC* pPC, WORD wLayerID)
{
    BYTE byResult = CGameWorld::OnPCLeave(pPC, wLayerID);
    pPC->IsPC();
    return byResult;
}

// ---------------------------------------------------------------------------------------------
// CGameWorld_RocTop

namespace
{

// off_ADE8C4: the delays of the remaining time messages (3 h .. 3 h 29 min).
const DWORD s_adwRocTopMessageDelay[6] =
{
    10800000, 11700000, 12000000, 12300000, 12420000, 12540000
};

// The layer data value of slot 13: only the low DWORD is set.
// BUG(GS-2471): the binary leaves the high DWORD as the stack had it; 0 here.
inline void SetRocTopData(CGameWorldLayer* pLayer, const char* pszName, DWORD dwValue)
{
    __int64 nValue = 0;
    *(DWORD*)&nValue = dwValue;
    pLayer->SetData(pszName, &nValue);
}

// The code name of the object equals pszName (CompareStringA, locale 0x400, NORM_IGNORECASE |
// NORM_IGNOREKANATYPE).
inline BOOL IsCodeName(CGObj* pObj, const char* pszName)
{
    const char* pszCodeName = pObj->GetCodeName();
    int nLen2 = lstrlenA(pszName);
    int nLen1 = lstrlenA(pszCodeName);
    return CompareStringA(0x400, 0x10001, pszCodeName, nLen1, pszName, nLen2) == CSTR_EQUAL;
}

// The user count of the layer to the log (slots 14 / 15).
inline void LogRocTopUserCount(CGameWorld* pWorld, WORD wLayerID)
{
    CGameWorldLayer* pLayer = pWorld->GetLayer(wLayerID);
    LogPrintf(0, "RocWorldInfo Layer : %d UserCount : %d ", wLayerID,
              (int)pLayer->GetUsers()->size());
}

}  // namespace

// CGameWorld_RocTop::ctor
CGameWorld_RocTop::CGameWorld_RocTop()
{
    m_dw3C = 1;
}

// sub_5FD060
CGameWorld_RocTop::~CGameWorld_RocTop()
{
}

// sub_5EE6B0 (shared slot 10)
int CGameWorld_RocTop::Slot10(const WORD* pwWorldID, WORD /*wKind*/, DWORD /*a3*/, DWORD /*a4*/)
{
    if ((DWORD)*pwWorldID != (DWORD)m_pRef->ID)
    {
        BSAssertFail();
        return 0;
    }
    return (int)(INT_PTR)m_pRef;
}

// CGameWorld_RocTop::vf13
CGameWorldLayer* CGameWorld_RocTop::CreateLayer(DWORD dwInstanceID, WORD wLayerID,
                                                const DWORD* pdw14,
                                                const sGameWorldCreateParam* pParam,
                                                BYTE* pbyResult)
{
    CGameWorldLayer* pLayer =
        CGameWorld::CreateLayer(dwInstanceID, wLayerID, pdw14, pParam, pbyResult);
    if (pLayer)
    {
        DWORD dwNow = GetTickCount();
        SetRocTopData(pLayer, "RocTop_Initialstage", 0);
        SetRocTopData(pLayer, "RocTop_ElapsedTime", 0);
        SetRocTopData(pLayer, "RocTop_LastTime", dwNow);
        SetRocTopData(pLayer, "RocTop_NextEventTime", 0);
        SetRocTopData(pLayer, "RocTop_pRocObject", 0);
        SetRocTopData(pLayer, "RocTop_Step", 0);
        SetRocTopData(pLayer, "RocTop_CrazyMessageStep", 0);
        SetRocTopData(pLayer, "RocTop_EscapeMessageStep", 0);
        SetRocTopData(pLayer, "RocTop_MOB_RM_SPIRITS", 1);
        SetRocTopData(pLayer, "RocTop_MOB_RM_SPIRITS_CLON", 1);
        SetRocTopData(pLayer, "RocTop_MOB_RM_SPIRITS_CLON2", 1);
        SetRocTopData(pLayer, "RocTop_MOB_RM_SPIRITS_CLON3", 1);
        pLayer->GetEventHandlers()->AddHandler(
            2, 19, new ROCTOP_WORLD_EVENT_HANDLERS::OnUpdate_InitialSpawn, NULL);
        pLayer->GetEventHandlers()->AddHandler(
            2, 19, new ROCTOP_WORLD_EVENT_HANDLERS::OnUpdate, NULL);
        SetRocTopData(pLayer, "RocTop_Initialstage", 1);
    }
    m_dwCloseTick = GetTickCount() + 600000;
    return pLayer;
}

// CGameWorld_RocTop::vf14: the handlers are added to the object's own handlers (slot 181).
BYTE CGameWorld_RocTop::OnObjectEnter(WORD wLayerID, CGObj* pObj)
{
    BYTE byResult = CGameWorld::OnObjectEnter(wLayerID, pObj);
    if (!pObj->GetEventHandlers())
    {
        BSAssertFail();
        return byResult;
    }
    if (pObj->IsMonster() == 1)
    {
        if (IsCodeName(pObj, "MOB_RM_ROC"))
        {
            CEVENTHandler* pHandler = new ROCTOP_WORLD_EVENT_HANDLERS::OnTimer_Second;
            pHandler->SetTimer(3600000, 0);
            pObj->GetEventHandlers()->AddHandler(1, 31, pHandler, NULL);
            pHandler = new ROCTOP_WORLD_EVENT_HANDLERS::OnTimer;
            pHandler->SetTimer(300000, 300000);
            pObj->GetEventHandlers()->AddHandler(1, 20, pHandler, NULL);
            pHandler = new ROCTOP_WORLD_EVENT_HANDLERS::OnTimer_Second_WorldClosed;
            pHandler->SetTimer(12600000, 0);
            pObj->GetEventHandlers()->AddHandler(1, 31, pHandler, NULL);
            pHandler = new ROCTOP_WORLD_EVENT_HANDLERS::OnRocDead;
            pObj->GetEventHandlers()->AddHandler(0, 2, pHandler, NULL);
            for (int i = 0; i < 6; ++i)
            {
                pHandler = new ROCTOP_WORLD_EVENT_HANDLERS::OnTimer_Second_SendMessageTimeRemaining;
                pHandler->SetTimer(s_adwRocTopMessageDelay[i], 0);
                pObj->GetEventHandlers()->AddHandler(1, 31, pHandler, NULL);
            }
            __int64* pnRoc = pObj->GetWorldLayerData("RocTop_pRocObject");
            *(DWORD*)pnRoc = (DWORD)(DWORD_PTR)pObj;
            pObj->SetWorldLayerData("RocTop_pRocObject", pnRoc);
        }
        else if (IsCodeName(pObj, "MOB_RM_TAHOMET_ROC")
                 || !Util_StrCmpNoCase(pObj->GetCodeName(), "MOB_RM_WINGTRIBEKNIGHT"))
        {
            pObj->GetEventHandlers()->AddHandler(
                0, 2, new ROCTOP_WORLD_EVENT_HANDLERS::OnSealStoneSpawnMonsterDead, NULL);
        }
        LogPrintf(0x3000000, "RocWorldLog MonsterAdvent MonsterCodename: [%s]",
                  pObj->GetCodeName());
    }
    if (pObj->IsPC() && pObj->IsPC() == 1)
        LogRocTopUserCount(this, wLayerID);
    return byResult;
}

// CGameWorld_RocTop::vf15
BYTE CGameWorld_RocTop::OnPCLeave(CGObjPC* pPC, WORD wLayerID)
{
    BYTE byResult = CGameWorld::OnPCLeave(pPC, wLayerID);
    if (pPC->IsPC() == 1)
        LogRocTopUserCount(this, wLayerID);
    return byResult;
}

// CGameWorld_RocTop::vf20: the upper half of eax is the binary's leftover, 0 here.
DWORD CGameWorld_RocTop::CheckEnter(CGObjPC* pPC, WORD wLayerID)
{
    if (m_pRef && !m_pRef->WorldCodeName128.compare("INS_ROC_TOP")
        && (pPC->m_COSManager.m_pRide || pPC->m_COSManager.GetCart()))
    {
        return 0x1C30;
    }
    return CGameWorld::CheckEnter(pPC, wLayerID);
}

// CGameWorld_RocTop::vf47
BYTE CGameWorld_RocTop::CheckWorldLayer(const WORD* pwWorldLayer)
{
    if (!GetLayer(pwWorldLayer[1]))
    {
        BSAssertFail();
        return 0;
    }
    if (!g_pRocTopManager)
        BSAssertFail();
    g_pRocTopManager->SetWorldKey(*(const DWORD*)pwWorldLayer);
    return 1;
}

// CGameWorld_RocTop::vf48
int CGameWorld_RocTop::Slot48()
{
    if (!m_pRef)
        return 1;
    int nResult = m_pRef->WorldCodeName128.compare("INS_ROC_TOP");
    if (nResult)
        return 1;
    return nResult;
}
