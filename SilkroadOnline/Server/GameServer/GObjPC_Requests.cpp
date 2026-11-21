// GObjPC_Requests.cpp: NPC and COS requests of a player (part 41) and the COS release.

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GObjChar.h"
#include "GameServer/GObjCOS_Summoned.h"
#include "GameServer/GObjNPCNPC.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPC_Calls.h"
#include "GameServer/GObjPC_COSManager.h"
#include "GameServer/GObjPC_Requests.h"

namespace
{

const WORD MSG_MOUNT_ACK            = 0xB0CB;
const WORD MSG_GACHA_ACK            = 0xB118;
const WORD MSG_INTERACTION18_ACK    = 0xB119;

// The target filter of the NPC requests (GObjChar_FindTarget; the original pushes a DWORD whose
// low WORD only is set).
const DWORD TARGET_FILTER_NPC       = 326;

} // namespace

void GObjPC_OnGachaReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pTarget = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_NPC);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_GACHA_ACK, wResult);
        return;
    }
    wResult = static_cast<CGObjNPCNPC*>(pTarget)->OnGachaRequest(pPC, pMsg);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GACHA_ACK, wResult);
}

void GObjPC_OnInteraction18Req(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pTarget = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_NPC);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_INTERACTION18_ACK, wResult);
        return;
    }
    wResult = static_cast<CGObjNPCNPC*>(pTarget)->OnInteraction18Request(pPC);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_INTERACTION18_ACK, wResult);
}

// Byte 1 mounts the COS of the ID (refused with 5 in motion state, 11 in an active state), byte 0
// dismounts (refused with 5 unless the state byte 14 is 1); anything else answers 2.
void GObjPC_OnMountReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byMount = pMsg->ReadForwardOnly<BYTE>();
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    WORD wResult = 2;
    if (byMount == 1)
    {
        if (pPC->GetMotionState())
        {
            GObjPC_SendError(pPC, MSG_MOUNT_ACK, 5);
            return;
        }
        if (pPC->m_pLifeState[13])
        {
            GObjPC_SendError(pPC, MSG_MOUNT_ACK, 11);
            return;
        }
        if (GObjPC_MountCOS(&wResult, dwGameID, pPC))
            return;
    }
    else if (!byMount)
    {
        if (pPC->m_pLifeState[14] != 1)
        {
            GObjPC_SendError(pPC, MSG_MOUNT_ACK, 5);
            return;
        }
        if (GObjPC_DismountCOS(&wResult, pPC))
            return;
    }
    GObjPC_SendError(pPC, MSG_MOUNT_ACK, wResult);
}

WORD GObjPC_OnCOSCommandReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    return pPC->m_COSManager.OnCOSCommand(dwGameID, pMsg);
}

BOOL GObjPC_AddPetData(CGObjPC* pPC, CharData* pData)
{
    return pPC->m_COSManager.AddPetData(pData);
}

// The reason block goes to the unused fourth argument of ReleaseCOSByID; a failure disconnects
// the player (4).
void PC_ReleaseCOS(DWORD* pdwReason, BYTE byFlag, DWORD dwArg, CGObjPC* pPC, DWORD dwCOSGameID)
{
    if (!pPC->m_COSManager.ReleaseCOSByID(dwCOSGameID, dwArg, byFlag, (DWORD)pdwReason))
    {
        LogPrintf(0x1000000, "PC::RelaseCOS() Failed!!!");
        GObjPC_Disconnect(pPC, 4);
    }
}
