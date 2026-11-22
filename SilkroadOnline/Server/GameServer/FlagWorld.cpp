#include "GameServer/FlagWorld.h"

#include <string.h>
#include <algorithm>
#include <list>
#include <map>
#include <string>

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/MassiveMsg.h"     // g_pBSNet
#include "GameServer/GameServerExtern.h"    // MainProcess_SendToShardManager
#include "GameServer/GObj.h"
#include "GameServer/MainProcess.h"         // GetSingleton_CMainProcess (m_ShardInfo)

// sub_644970
void* FlagWorldTeam_SetHolderJID(void* pTeam, DWORD dwJID)
{
    *(DWORD*)((BYTE*)pTeam + 0x90) = dwJID;
    return pTeam;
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

// sub_644910
BYTE FlagWorld_GetTeamOfJID(void* pWorld, DWORD dwJID)
{
    std::map<DWORD, BYTE>& teams = *(std::map<DWORD, BYTE>*)((BYTE*)pWorld + 0x1C);
    std::map<DWORD, BYTE>::iterator it = teams.find(dwJID);
    if (it == teams.end())
        return 0xFF;
    return it->second;
}

// sub_645C40
BOOL FlagWorld_HasListEntry34(void* pObj, DWORD dwValue)
{
    std::list<DWORD>& entries = *(std::list<DWORD>*)((BYTE*)pObj + 0x34);
    std::list<DWORD>::iterator it = entries.begin();
    while (it != entries.end() && *it != dwValue)
        ++it;
    return it != entries.end();
}

// sub_645790: the substring is a local std::string (destroyed on every return).
BYTE FlagWorldManager_GetKisaengFlag(CGObjChar* pNPC, CGObjChar* pPC, CFlagWorldManager* pMgr)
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
    std::list<DWORD>& listJID = *(std::list<DWORD>*)((BYTE*)pMgr + 0x34);
    if (std::find(listJID.begin(), listJID.end(), dwJID) != listJID.end())
        return 1;
    return 2;
}

// sub_645E20
BOOL FlagWorld_SendShardResult74B0(DWORD dwValue)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(0x74B0);
    BYTE byKind = 2;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&dwValue, 4);
    MainProcess_SendToShardManager(pMsg);
    return TRUE;
}
