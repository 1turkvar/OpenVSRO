#include "GameServer/FlagWorld.h"

#include <list>

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/MassiveMsg.h"     // g_pBSNet
#include "GameServer/GameServerExtern.h"    // MainProcess_SendToShardManager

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

// sub_645C40
BOOL FlagWorld_HasListEntry34(void* pObj, DWORD dwValue)
{
    std::list<DWORD>& entries = *(std::list<DWORD>*)((BYTE*)pObj + 0x34);
    std::list<DWORD>::iterator it = entries.begin();
    while (it != entries.end() && *it != dwValue)
        ++it;
    return it != entries.end();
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
