// GObjPC_NPCService.cpp: the repair and the designated teleport point requests of a player at an
// NPC (part 42).

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjNPCNPC.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/Object/GObjPC_Requests.h"
#include "SR_GameServer/LogBuilder.h"

namespace
{

const WORD MSG_REPAIR_REQ           = 0x703E;
const WORD MSG_REPAIR_ALL_REQ       = 0x703F;
const WORD MSG_REPAIR_ACK           = 0xB03E;
const WORD MSG_REPAIR_ALL_ACK       = 0xB03F;
const WORD MSG_DESIGNATE_ACK        = 0xB059;

// The target filters of GObjChar_FindTarget.
const DWORD TARGET_FILTER_REPAIR    = 70;
const DWORD TARGET_FILTER_DESIGNATE = 48;

// The teleport flag of the reference object that lets the NPC designate the return point.
const BYTE TELEPORT_FLAG_DESIGNATE  = 7;

// The log operation of the repair costs.
const BYTE LOG_OP_REPAIR            = 0x50;

// The 0x703F handler of the original is a stub that answers 5 (its code is shared with
// CAIState_HOMING::vf01, 0x53E0F0).
inline WORD RepairAllStub()
{
    return 5;
}

} // namespace

// The NPC ID is read. 0x703E repairs through the NPC (CGObjNPCNPC 0x4C7A10), 0x703F answers 5;
// the save (0xC0), {1} on the answer opcode and the log of the gold spent.
void GObjPC_OnRepairReq(CGObjPC* pPC, CMsg* pMsg)
{
    CGObjChar* pNPC = NULL;
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    WORD wAck = 0;
    WORD wOpcode = pMsg->GetOpcode();
    if (wOpcode == MSG_REPAIR_REQ)
        wAck = MSG_REPAIR_ACK;
    else if (wOpcode == MSG_REPAIR_ALL_REQ)
        wAck = MSG_REPAIR_ALL_ACK;
    else
        BSAssertFail();
    __int64 nGoldBefore = ((CInstancePC*)pPC->m_pRecord)->RemainGold;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pNPC, TARGET_FILTER_REPAIR);
    if (wResult == 1)
    {
        if (pNPC->IsNPCNPC() != 1)
        {
            wResult = 3;
        }
        else
        {
            if (pMsg->GetOpcode() == MSG_REPAIR_REQ)
                wResult = ((CGObjNPCNPC*)pNPC)->OnRepairRequest(pPC, pMsg);
            else
                wResult = RepairAllStub();
            if (wResult == 1)
            {
                pPC->BackupData(0xC0, 0);
                CMsg* pAck = pPC->AllocMsgForPeer(wAck);
                BYTE byOk = 1;
                pAck->WriteBytes(&byOk, 1);
                pPC->SendMsgToPeer(pAck);
                __int64 nSpent = nGoldBefore - ((CInstancePC*)pPC->m_pRecord)->RemainGold;
                if (nSpent < 0)
                    BSAssertFail();
                GetSingleton_CLogBuilder()->LogItem(pPC, NULL, LOG_OP_REPAIR, 0xFE, 0xFE, 6,
                                                    -nSpent, NULL, NULL, 0);
                return;
            }
        }
    }
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, wAck, wResult);
}

// The NPC ID is read; a teleport NPC with the designate flag becomes the return point of the
// player (AppointedTeleport = its RefObjID) and {1} is answered.
void GObjPC_OnDesignateReq(CGObjPC* pPC, CMsg* pMsg)
{
    CGObjChar* pNPC = NULL;
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pNPC, TARGET_FILTER_DESIGNATE);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_DESIGNATE_ACK, wResult);
        return;
    }
    const RefObjCommon* pRef = (const RefObjCommon*)pNPC->m_pRecord->m_pRefObj;
    std::set<BYTE>::const_iterator it = pRef->TeleportFlags.find(TELEPORT_FLAG_DESIGNATE);
    if (pNPC->IsTeleportGate() != 1 || it == pRef->TeleportFlags.end())
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_DESIGNATE_ACK, 3);
        return;
    }
    int nRefObjID = (int)pNPC->GetRefObjID();
    CInstancePC* pRecord = (CInstancePC*)pPC->m_pRecord;
    // sub_51DB20 (GS43): the column setter of AppointedTeleport.
    if (nRefObjID != pRecord->AppointedTeleport)
        pRecord->SetColumn(&InstancePCData::AppointedTeleport, nRefObjID);
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_DESIGNATE_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}
