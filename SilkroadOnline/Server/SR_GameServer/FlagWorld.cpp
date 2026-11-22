#include "SR_GameServer/FlagWorld.h"

#include <string.h>
#include <algorithm>
#include <list>
#include <map>
#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/ByteStream.h"
#include "SR_GameServer/GameServerExtern.h"    // MainProcess_SendToShardManager, Game_FindPCByJID
#include "SR_GameServer/GItemEquip.h"          // GObjPC_IsInFreeBattleTeam
#include "SR_GameServer/GItemMonsterCapsule.h" // GameReferenceData_FindSkillByCodeName
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjPC_Social.h"       // GObjPC_GetGuildByte44
#include "SR_GameServer/MainProcess.h"         // GetSingleton_CMainProcess (m_ShardInfo)
#include "SR_GameServer/Region.h"              // CRegion

// CompareStringA(0x400, NORM_IGNORECASE | SORT_STRINGSORT) == CSTR_EQUAL, the length of the
// second string taken first.
static inline BOOL StrEqualNoCase(const char* psz1, const char* psz2)
{
    int n2 = lstrlenA(psz2);
    int n1 = lstrlenA(psz1);
    return CompareStringA(0x400, 0x10001, psz1, n1, psz2, n2) == CSTR_EQUAL;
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
        m_aSpot[i].m_afPos[0] = 0.0f;
        m_aSpot[i].m_afPos[1] = 0.0f;
        m_aSpot[i].m_afPos[2] = 0.0f;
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
    CGObjPC* pPC = Game_FindPCByJID(dwJID);
    if (!pPC)
        return 2;
    float afPos[3];
    FlagWorld_GetTeamPosition(afPos, byTeam);
    return GObj_Cast(pPC)->MoveTo(pdwWorldLayer, m_wRegionID, afPos[0], afPos[1], afPos[2], 2)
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
    CGObjPC* pPC = Game_FindPCByJID(dwJID);
    if (!pPC)
        return;
    CGObj* pObj = GObj_Cast(pPC);
    CMsg* pAck = pObj->AllocMsgForPeer(0x34B1);
    BYTE byAckKind = 0xFF;
    pAck->WriteBytes(&byAckKind, 1);
    pAck->WriteBytes(&byResult, 1);
    pObj->SendMsgToPeer(pAck);
}

// sub_648270. g_pMap is only asserted (GetSingleton_CMap); the region ID is read before the
// world / layer.
BOOL CFlagWorldManager::CanParticipate(DWORD dwJID)
{
    CGObjPC* pPC = Game_FindPCByJID(dwJID);
    if (!pPC)
        return FALSE;
    CGObj* pObj = GObj_Cast(pPC);
    if (!pObj->IsPC())
        return FALSE;
    if (pObj->GetLifeState() != 1)
        return FALSE;
    BYTE byState = pObj->m_pLifeState[6];
    if (byState == 7 || byState == 4 || byState == 6 || byState == 2 || pObj->GetJobState() != 4
        || GObjPC_IsInFreeBattleTeam(pPC) || GObjPC_GetGuildByte44(pPC))
    {
        return FALSE;
    }
    GetSingleton_CMap();
    WORD wRegionID;
    wRegionID = *pObj->GetRegionID(&wRegionID);
    GOBJ_POSITION pos;
    CRegion* pRegion = (CRegion*)Map_FindRegion((DWORD*)pObj->GetWorldID(&pos), wRegionID);
    if (!pRegion)
    {
        BSAssertFail();
        return FALSE;
    }
    if (((const BYTE*)pRegion->m_pRef)[2] == 1)
        return FALSE;
    return pObj->QB_IsBlocked(0x40000) != 1;
}

// sub_648360. The JIDs are read while 4 bytes are left.
void CFlagWorldManager::OnParticipantLevelsReq(CMsg* pMsg)
{
    CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
    pOut->SetOpcode(0xB4B7);
    while (pMsg->GetUnreadSize() >= 4)
    {
        DWORD dwJID;
        *pMsg >> dwJID;
        BYTE byResult;
        if (!Game_FindPCByJID(dwJID))
        {
            byResult = 2;
            pOut->WriteBytes(&dwJID, 4);
        }
        else
        {
            BOOL bCan = CanParticipate(dwJID);
            pOut->WriteBytes(&dwJID, 4);
            byResult = bCan ? 1 : 0;
        }
        pOut->WriteBytes(&byResult, 1);
    }
    MainProcess_SendToShardManager(pOut);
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
    MainProcess_SendToShardManager(pMsg);
    return TRUE;
}

// sub_645740
float* FlagWorld_GetTeamPosition(float* pfPos, BYTE byTeam)
{
    if (byTeam == 0)
    {
        pfPos[0] = 2104.0f;
        pfPos[1] = 0.0f;
        pfPos[2] = -8.0f;
    }
    else if (byTeam == 1)
    {
        pfPos[0] = -183.0f;
        pfPos[1] = 0.0f;
        pfPos[2] = 5.0f;
    }
    else
    {
        pfPos[0] = 0.0f;
        pfPos[1] = 0.0f;
        pfPos[2] = 0.0f;
    }
    return pfPos;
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
