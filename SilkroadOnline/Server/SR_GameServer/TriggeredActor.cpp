#include "SR_GameServer/TriggeredActor.h"

#include <deque>
#include <map>
#include <vector>

#include <string.h>
#include <algorithm>
#include <list>
#include <string>
#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/ByteStream.h"
#include "SR_GameServer/GameServerExtern.h"    // CMainProcess::SendToShardManager, CGame::FindPCByJID
#include "SR_GameServer/GItemEquip.h"          // CGObjPC::IsInFreeBattleTeam
#include "SR_GameServer/GItemMonsterCapsule.h" // GameReferenceData_FindSkillByCodeName
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/EventHandlers.h"       // CEventHandlers::AddBeforeHandler
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/MainProcess.h"         // GetSingleton_CMainProcess (m_ShardInfo)
#include "SR_GameServer/Region.h"              // CRegion
#include "SR_GameServer/GObjMob.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameEventArg.h"
#include "SR_GameServer/SiegeFortressMgr.h"

// EventHandlers.cpp: the leaf functions of the game event handlers (GS88): the handler object
// CEVENTHandler (GObjMob.h) and the handler table CEventHandlers (GObj.h). The rest of both
// classes comes with a later chunk.

namespace
{

typedef std::map<std::string, std::string> TriggerParamMap;

}  // namespace

// CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE) == CSTR_EQUAL, the length of the
// second string taken first.
static inline BOOL StrEqualNoCase(const char* psz1, const char* psz2)
{
    int n2 = lstrlenA(psz2);
    int n1 = lstrlenA(psz1);
    return CompareStringA(0x400, 0x10001, psz1, n1, psz2, n2) == CSTR_EQUAL;
}

// sub_63E5D0: push eax (the event), eax = the pushed kind, call sub_63D450.
BOOL CEventHandlers::HasNoHandlerOfEvent(int nEvent, int nKind)
{
    return HasNoHandler(nKind, nEvent);
}

// sub_640D30
void CTriggeredActor::Reset()
{
    m_dw48 = 0;
    m_dw94 = 0;
    m_dw40 = 0;
    m_dw44 = 0;
    m_dw98 = 0;
    m_vec4C.erase(m_vec4C.begin(), m_vec4C.end());
}

// sub_641160
DWORD CTriggeredActor::PopQueued()
{
    DWORD dwResult = 0;
    if (!m_queue.empty())
    {
        dwResult = m_queue.front();
        m_queue.pop_front();
    }
    return dwResult;
}

// sub_641F40: the key is looked up twice.
std::string* TriggerData_FindValue(const std::string& strKey, void* pData)
{
    TriggerParamMap& params = *(TriggerParamMap*)((BYTE*)pData + 4);
    if (params.find(strKey) == params.end())
        return NULL;
    return &params.find(strKey)->second;
}

// ---------------------------------------------------------------------------------------------
// CFlagWorldMatch

// sub_644380
CFlagWorldMatch::CFlagWorldMatch()
{
    m_wWorldID = 1;
    m_wLayerID = 1;
    for (int i = 0; i < 3; ++i)
    {
        m_aSpot[i].m_dw00 = 0;
        m_aSpot[i].m_dw04 = 0;
        m_aSpot[i].m_w08 = 0;
        m_aSpot[i].m_vPos.x = 0.0f;
        m_aSpot[i].m_vPos.y = 0.0f;
        m_aSpot[i].m_vPos.z = 0.0f;
        m_aState[i].m_dw00 = 1;
        m_aState[i].m_dw04 = 1;
        m_aState[i].m_dw08 = 0;
        m_aState[i].m_dw0C = 0;
        m_apTeamObj[i] = NULL;
    }
    m_by8C = 0;
    m_dwHolderJID = 0;
    m_dwC4 = 0;
    m_vecScore.push_back(0);
    m_vecScore.push_back(0);
}

// sub_6444E0
CFlagWorldMatch::~CFlagWorldMatch()
{
}

// sub_644800
void CFlagWorldMatch::AddMember(DWORD dwJID)
{
    if (std::find(m_listMember.begin(), m_listMember.end(), dwJID) != m_listMember.end())
    {
        BSAssertFail();
        return;
    }
    m_listMember.push_back(dwJID);
}

// sub_644880
void CFlagWorldMatch::RemoveMember(DWORD dwJID)
{
    std::list<DWORD>::iterator it = std::find(m_listMember.begin(), m_listMember.end(), dwJID);
    if (it != m_listMember.end())
        m_listMember.erase(it);
}

// sub_6448E0
void CFlagWorldMatch::SetTeamOfJID(DWORD dwJID, BYTE byTeam)
{
    m_mapTeam.insert(TeamByJIDMap::value_type(dwJID, byTeam));
}

// sub_644910
BYTE CFlagWorldMatch::GetTeamOfJID(DWORD dwJID)
{
    TeamByJIDMap::iterator it = m_mapTeam.find(dwJID);
    if (it == m_mapTeam.end())
        return 0xFF;
    return it->second;
}

// sub_644970
CFlagWorldMatch* CFlagWorldMatch::SetHolderJID(DWORD dwJID)
{
    m_dwHolderJID = dwJID;
    return this;
}

// ---------------------------------------------------------------------------------------------
// CFlagWorldManager

// sub_644CB0. The structure map is walked by its size taken before the loop.
BOOL CFlagWorldManager::Initialize()
{
    typedef std::map<DWORD, const BYTE*> RefStructureMap;
    RefStructureMap& mapStruct =
        *(RefStructureMap*)((BYTE*)GetSingleton_CGameReferenceData() + 0xD0);
    RefStructureMap::iterator it = mapStruct.begin();
    size_t nCount = mapStruct.size();
    for (size_t i = 0; i < nCount; ++i, ++it)
    {
        const BYTE* pEntry = it->second;
        const std::string& strCodeName = *(const std::string*)(pEntry + 8);
        if (StrEqualNoCase(strCodeName.c_str(), "STRUCTURE_POS_EVENT_GATE_BLUE")
            || StrEqualNoCase(strCodeName.c_str(), "STRUCTURE_POS_EVENT_GATE_RED"))
        {
            m_vecGatePos.push_back(pEntry);
        }
    }

    {
        std::string strSkill;
        strSkill.assign("SKILL_EVENT_FLAG_GET_01", 0x17);
        m_pFlagSkill1 = GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                              strSkill);
    }
    {
        std::string strSkill;
        strSkill.assign("SKILL_EVENT_FLAG_GET_01", 0x17);
        m_pFlagSkill2 = GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                              strSkill);
    }
    if (m_pFlagSkill1 && m_pFlagSkill2)
        return TRUE;
    LogPrintf(0x2000001, "Flag world skill effect not available!!");
    return FALSE;
}

// sub_6454B0
int CFlagWorldManager::MovePlayerToTeam(DWORD dwJID, DWORD* pdwWorldLayer, BYTE byTeam)
{
    CGObjPC* pPC = CGame::FindPCByJID(dwJID);
    if (!pPC)
        return 2;
    Vector3 vPos;
    GetTeamPosition(&vPos, byTeam);
    return GObj_Cast(pPC)->MoveTo(pdwWorldLayer, m_wRegionID, vPos.x, vPos.y, vPos.z, 2)
           == 0;
}

// sub_645520
void CFlagWorldManager::CreateMatch(CMsg* pMsg)
{
    WORD wWorldID;
    WORD wLayerID;
    *pMsg >> wWorldID;
    *pMsg >> wLayerID;
    CFlagWorldMatch* pMatch = new CFlagWorldMatch;
    pMatch->m_wWorldID = wWorldID;
    pMatch->m_wLayerID = wLayerID;
    m_mapMatch.insert(MatchMap::value_type(pMatch->GetWorldLayer(), pMatch));
}

// sub_645600
void CFlagWorldManager::AddMatchMember(CMsg* pMsg)
{
    WORD awWorldLayer[2] = { 1, 1 };
    DWORD dwJID;
    *pMsg >> awWorldLayer[0];
    *pMsg >> awWorldLayer[1];
    *pMsg >> dwJID;
    MatchMap::iterator it = m_mapMatch.find(MAKELONG(awWorldLayer[0], awWorldLayer[1]));
    if (it != m_mapMatch.end() && it->second)
        it->second->AddMember(dwJID);
}

// sub_6456A0
void CFlagWorldManager::RemoveMatchMember(CMsg* pMsg)
{
    WORD awWorldLayer[2] = { 1, 1 };
    DWORD dwJID;
    *pMsg >> awWorldLayer[0];
    *pMsg >> awWorldLayer[1];
    *pMsg >> dwJID;
    MatchMap::iterator it = m_mapMatch.find(MAKELONG(awWorldLayer[0], awWorldLayer[1]));
    if (it != m_mapMatch.end() && it->second)
        it->second->RemoveMember(dwJID);
}

// sub_645910. Other kinds are ignored (eax: kind - 2).
void CFlagWorldManager::OnParticipationResult(CMsg* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    if (byKind != 1 && byKind != 2)
        return;
    DWORD dwJID;
    BYTE byResult;
    *pMsg >> dwJID;
    *pMsg >> byResult;
    if (!byResult)
    {
        std::list<DWORD>::iterator it =
            std::find(m_listParticipant.begin(), m_listParticipant.end(), dwJID);
        if (byKind == 1)
        {
            if (it == m_listParticipant.end())
                m_listParticipant.push_back(dwJID);
        }
        else if (it != m_listParticipant.end())
        {
            m_listParticipant.erase(it);
        }
    }
    CGObjPC* pPC = CGame::FindPCByJID(dwJID);
    if (!pPC)
        return;
    CGObj* pObj = GObj_Cast(pPC);
    CMsg* pAck = pObj->AllocMsgForPeer(0x34B1);
    BYTE byAckKind = 0xFF;
    pAck->WriteBytes(&byAckKind, 1);
    pAck->WriteBytes(&byResult, 1);
    pObj->SendMsgToPeer(pAck);
}

// sub_645C40
BOOL CFlagWorldManager::IsParticipant(DWORD dwJID)
{
    std::list<DWORD>::iterator it = m_listParticipant.begin();
    while (it != m_listParticipant.end() && *it != dwJID)
        ++it;
    return it != m_listParticipant.end();
}

// sub_645790: the substring is a local std::string (destroyed on every return).
BYTE CFlagWorldManager::GetKisaengFlag(CGObjChar* pNPC, CGObjChar* pPC)
{
    if (!pNPC || !pPC || !GObj_Cast(pNPC)->IsNPCNPC() || !GObj_Cast(pPC)->IsPC()
        || !GetSingleton_CMainProcess()->m_ShardInfo.bFlagEvent)
    {
        return 0;
    }
    std::string strCode;
    strCode.assign("NPC_CH_EVENT_KISAENG1");
    if (!strstr(GObj_Cast(pNPC)->GetCodeName(), strCode.c_str()))
        return 0;
    DWORD dwJID = GObj_Cast(pPC)->GetJID();
    if (std::find(m_listParticipant.begin(), m_listParticipant.end(), dwJID)
        != m_listParticipant.end())
    {
        return 1;
    }
    return 2;
}

// sub_645E20
BOOL CFlagWorldManager::SendShardResult74B0(DWORD dwValue)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(0x74B0);
    BYTE byKind = 2;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&dwValue, 4);
    CMainProcess::SendToShardManager(pMsg);
    return TRUE;
}

// sub_646A70
void CFlagWorldManager::CloseEntry()
{
    if (m_bEntryOpen)
    {
        CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
        pMsg->SetOpcode(0x74B0);
        BYTE byKind = 9;
        pMsg->WriteBytes(&byKind, 1);
        CMainProcess::SendToShardManager(pMsg);
        m_bEntryOpen = 0;
    }
}

// ---------------------------------------------------------------------------------------------
// Chunk 80: the event monsters of a flag world match

// sub_644690
std::string CFlagWorldMatch::GetEventMonsterCodeName() const
{
    switch (m_by8C)
    {
    case 0:
    case 1:
        return std::string("MOB_EV_BEAR_25");
    case 2:
        return std::string("MOB_EV_FOX_45");
    case 3:
        return std::string("MOB_EV_RAVEN_60");
    case 4:
        return std::string("MOB_EV_PENGUIN_75");
    case 5:
        return std::string("MOB_EV_KANGAROO_85");
    case 6:
        return std::string("MOB_EV_JINN_95");
    default:
    {
        BSAssertFail();
        std::string str;
        str.assign("MOB_EV_BEAR_25", 14);
        return str;
    }
    }
}

// sub_6447A0. The cleared place, then the position (the stores in the binary's order).
GOBJ_PLACE CFlagWorldManager::GetEventMonsterPlace(int nSecond)
{
    GOBJ_PLACE place;
    place.z = 0.0f;
    place.dw00 = 0;
    place.y = 0.0f;
    place.dw04 = 0;
    place.x = 0.0f;
    place.wRegionID = 0x8009;
    if (nSecond)
    {
        place.x = 607.0f;
        place.y = 0.0f;
        place.z = 200.0f;
    }
    else
    {
        place.x = 1314.0f;
        place.y = 0.0f;
        place.z = 255.0f;
    }
    return place;
}

// sub_6445A0
FlagWorldTeamSpot* FlagWorldTeamSpot::SetForTeam(int nTeam)
{
    m_vPos.z = 0.0f;
    m_vPos.y = 0.0f;
    m_dw00 = 0;
    m_vPos.x = 0.0f;
    m_dw04 = 0;
    m_w08 = 0;
    switch (nTeam)
    {
    case 0:
        m_w08 = 0x8009;
        m_vPos.x = 992.0f;
        m_vPos.y = 0.0f;
        m_vPos.z = -340.0f;
        break;
    case 1:
        m_w08 = 0x8009;
        m_vPos.x = 1578.0f;
        m_vPos.y = 0.0f;
        m_vPos.z = 202.0f;
        break;
    case 2:
        m_w08 = 0x8009;
        m_vPos.x = 339.0f;
        m_vPos.y = 0.0f;
        m_vPos.z = 198.0f;
        break;
    default:
        BSAssertFail();
        break;
    }
    return this;
}

// sub_644A80
void CFlagWorldMatch::RemovePlayer(CGObj* pObj)
{
    if (!pObj || !pObj->IsPC())
        return;
    DWORD dwJID = pObj->GetJID();
    std::map<DWORD, DWORD>::iterator it = m_map28.find(dwJID);
    if (it != m_map28.end())
        m_map28.erase(it);
}

// sub_645740
Vector3* CFlagWorldManager::GetTeamPosition(Vector3* pPos, BYTE byTeam)
{
    if (byTeam == 0)
    {
        pPos->x = 2104.0f;
        pPos->y = 0.0f;
        pPos->z = -8.0f;
    }
    else if (byTeam == 1)
    {
        pPos->x = -183.0f;
        pPos->y = 0.0f;
        pPos->z = 5.0f;
    }
    else
    {
        pPos->x = 0.0f;
        pPos->y = 0.0f;
        pPos->z = 0.0f;
    }
    return pPos;
}

// ---------------------------------------------------------------------------------------------
// Chunk 43

// sub_645B70. The match lookup is the folded hash map find of CPartyManager::FindParty.
void CFlagWorldManager::WriteToStream(CByteStream* pStream, CGObjPC* pPC)
{
    if (!pPC)
        return;
    GOBJ_POSITION pos;
    GObj_Cast(pPC)->GetWorldID(&pos);
    if (pos.wGameWorldID != 1)
    {
        MatchMap::iterator it = m_mapMatch.find(*(DWORD*)&pos);
        CFlagWorldMatch* pMatch = it == m_mapMatch.end() ? NULL : it->second;
        if (pMatch)
        {
            pStream->Write<BYTE>(pMatch->GetTeamOfJID(GObj_Cast(pPC)->GetJID()));
            return;
        }
    }
    pStream->Write<BYTE>(0xFF);
}

// sub_646160
BOOL CFlagWorldManager::Sub646160(CGObjChar* pOwner, CGObjChar* pCaster)
{
    GOBJ_POSITION posCaster;
    GOBJ_POSITION posOwner;
    if (*(DWORD*)GObj_Cast(pCaster)->GetWorldID(&posCaster)
        != *(DWORD*)GObj_Cast(pOwner)->GetWorldID(&posOwner))
        return 0;
    MatchMap::iterator it = m_mapMatch.find(*(DWORD*)GObj_Cast(pCaster)->GetWorldID(&posOwner));
    CFlagWorldMatch* pMatch = it == m_mapMatch.end() ? NULL : it->second;
    if (!pMatch)
        return 0;
    if (GObj_Cast(pCaster)->IsMonster())
        return 1;
    if (GObj_Cast(pOwner)->IsMonster())
        return 1;
    if (GObj_Cast(pCaster)->IsPC() && GObj_Cast(pOwner)->IsPC())
    {
        BYTE byTeam = pMatch->GetTeamOfJID(GObj_Cast(pCaster)->GetJID());
        if (byTeam != pMatch->GetTeamOfJID(GObj_Cast(pOwner)->GetJID()))
            return 1;
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// The triggered actors (chunk 44)

// sub_63EC40
__int64 TriggeredActor_HashName(std::string strName)
{
    const char* p = strName.c_str();
    __int64 nHash = 5381;
    while (*p)
    {
        nHash = nHash * 33 + (__int64)(signed char)*p;
        ++p;
    }
    return nHash;
}

// sub_640D50
void CTriggeredActor::Trigger(const std::string& strName)
{
    if (!m_dw94 && !Initialize())
    {
        BSAssertFail();
        m_dw94 = 4;
    }
    std::map<std::string, int>::iterator it = m_mapCondition.find(strName);
    if (it != m_mapCondition.end())
        ++it->second;
    if (m_dw94 != 1)
    {
        LogPrintf(0x2000000, "CTriggeredActor::Trigger -> Trigger status is invalid!!");
        BSAssertFail();
        return;
    }
    if (m_mapCondition.size())
    {
        for (it = m_mapCondition.begin(); it != m_mapCondition.end(); ++it)
        {
            if (!it->second)
                return;
        }
    }
    m_dw94 = 2;
}

// sub_640E50
void CTriggeredActor::ProcessQueue()
{
    if (m_dw94 != 2)
        return;
    while (!m_queueData.empty())
    {
        CTriggerDataPrototype* pData = m_queueData.at(0);
        if (ProcessData(pData) != 1)
            break;
        if (pData)
            delete pData;
        m_queueData.pop_front();
    }
    if (m_queueData.empty())
        m_dw94 = 4;
}

// sub_63F060: both maps hold objects deleted through their deleting destructor (the actors
// through 0x40B510, the same NULL-checked delete).
void CTriggeredActorMgr::Clear()
{
    ActorMap::iterator it;
    for (it = m_mapPrototype.begin(); it != m_mapPrototype.end(); ++it)
    {
        if (it->second)
            delete it->second;
    }
    m_mapPrototype.clear();
    for (it = m_mapActor.begin(); it != m_mapActor.end(); ++it)
    {
        if (it->second)
            delete it->second;
    }
    m_mapActor.clear();
}

// sub_63EE90: an existing key keeps its entry (the new prototype is then lost).
void CTriggeredActorMgr::RegisterPrototypes()
{
    CTriggeredActor* pActor = new CTriggeredWaveSpawner;
    m_mapPrototype.insert(ActorMap::value_type(TriggeredActor_HashName("WaveSpawner"), pActor));
    pActor = new CTriggeredPortalSpawner;
    m_mapPrototype.insert(ActorMap::value_type(TriggeredActor_HashName("PortalSpawner"), pActor));
    pActor = new CTriggeredMsgSender;
    m_mapPrototype.insert(ActorMap::value_type(TriggeredActor_HashName("MsgSender"), pActor));
}

// sub_63F1A0
void CTriggeredActorMgr::Reset()
{
    Clear();
    RegisterPrototypes();
}

// sub_63F2E0
void CTriggeredActorMgr::PushCommand(TriggeredActorCommand* pCommand)
{
    if (!pCommand)
        BSAssertFail();
    m_queueCommand.push_back(pCommand);
}

// ---------------------------------------------------------------------------------------------
// Chunk 80: the actor names, the actor creation and the update of the manager

// sub_63E5A0 (CEventHandlers, EventHandlers.h). The default list is the owner's member right
// after the handlers (raw offset: the owner classes, the quests, are not typed here).
int CEventHandlers::AddBeforeHandler(int nEvent, CEVENTHandler* pHandler, LinkMap* pList)
{
    if (!pHandler)
        BSAssertFail();
    LinkMap* pLinks = pList ? pList : (LinkMap*)((BYTE*)this + sizeof(CEventHandlers));
    return AddHandler(0, nEvent, pHandler, pLinks);
}

// sub_63E7D0
void CTriggeredActor::SetTypeName(const char* pszType)
{
    std::string strType(pszType, strlen(pszType));
    m_strType.assign(strType, 0, std::string::npos);
}

// sub_63E690
void CTriggeredActor::SetName(const char* pszName)
{
    std::string strName(pszName, strlen(pszName));
    SetName(strName);
}

// sub_63E740
void CTriggeredActor::SetName(const std::string& strName)
{
    m_strName.assign(strName, 0, std::string::npos);
    __int64 nHash = TriggeredActor_HashName(std::string(strName, 0, std::string::npos));
    m_dw40 = (DWORD)nHash;
    m_dw44 = (DWORD)(nHash >> 32);
}

// sub_63F1B0. 0x63FB80 is a find.
CTriggeredActor* CTriggeredActorMgr::CreateActor(DWORD dwValue, const char* pszType,
                                                 const char* pszName)
{
    __int64 nTypeHash = TriggeredActor_HashName(std::string(pszType, strlen(pszType)));
    ActorMap::iterator it = m_mapPrototype.find(nTypeHash);
    if (it == m_mapPrototype.end())
        return NULL;
    CTriggeredActor* pActor = it->second->Clone();
    if (!pActor)
    {
        BSAssertFail();
        return NULL;
    }
    pActor->m_dw90 = dwValue;
    pActor->SetTypeName(pszType);
    pActor->SetName(pszName);
    __int64 nKey = ((__int64)pActor->m_dw44 << 32) | pActor->m_dw40;
    m_mapActor.insert(ActorMap::value_type(nKey, pActor));
    return pActor;
}

// sub_63F300 (asm). The queue copy is a std::deque<CTriggeredActor*> (sub_63FBF0 / sub_63FF60).
void CTriggeredActorMgr::Update()
{
    while (!m_queueCommand.empty())
    {
        TriggeredActorCommand* pCommand = m_queueCommand.front();
        if (!pCommand)
        {
            BSAssertFail();
            return;
        }
        m_queueCommand.pop_front();
        Trigger(pCommand->m_str00, pCommand->m_str1C);
        delete pCommand;
    }

    std::deque<CTriggeredActor*> queueActor;
    for (ActorMap::iterator it = m_mapActor.begin(); it != m_mapActor.end(); ++it)
    {
        CTriggeredActor* pActor = it->second;
        if (!pActor)
        {
            BSAssertFail();
            return;
        }
        queueActor.push_back(pActor);
    }
    while (!queueActor.empty())
    {
        CTriggeredActor* pActor = queueActor.front();
        if (!pActor)
        {
            BSAssertFail();
            return;
        }
        queueActor.pop_front();
        if (pActor->m_dw94 == 0 && !pActor->Initialize())
        {
            BSAssertFail();
            pActor->m_dw94 = 4;
        }
        pActor->ProcessQueue();
        for (DWORD dwQueued = pActor->PopQueued(); dwQueued; dwQueued = pActor->PopQueued())
            m_queueCommand.push_back((TriggeredActorCommand*)dwQueued);
        if (pActor->IsDone())
        {
            __int64 nKey = ((__int64)pActor->m_dw44 << 32) | pActor->m_dw40;
            ActorMap::iterator itActor = m_mapActor.find(nKey);
            if (itActor == m_mapActor.end())
            {
                BSAssertFail();
                return;
            }
            m_mapActor.erase(itActor);
            delete pActor;                                      // CCmdSrcNet::Destroy (0x40B510)
            return;
        }
    }
}

// sub_63F650
void CTriggeredActorMgr::Trigger(const std::string& strTrigger, const std::string& strActor)
{
    __int64 nKey = TriggeredActor_HashName(std::string(strActor, 0, std::string::npos));
    ActorMap::iterator it = m_mapActor.find(nKey);
    if (it == m_mapActor.end())
        return;
    CTriggeredActor* pActor = it->second;
    if (!pActor)
    {
        BSAssertFail();
        return;
    }
    pActor->Trigger(strTrigger);
}

// ---------------------------------------------------------------------------------------------
// Chunk 66 (a callee of CGuildManager::RequestWar; order2 chunk 93)

// sub_648220 (IDA's CPartyManager::FindParty_wrap; world / layer in eax, manager in edi): the
// match lookup (the folded find of 0x645BE0) of the DWORD; neg / sbb / neg gives 1 or 0.
BOOL CFlagWorldManager::HasWorld(const DWORD* pdwWorldLayer)
{
    return m_mapMatch.find(*pdwWorldLayer) != m_mapMatch.end();
}
