#include "SR_GameServer/TJ_PenaltyKeeper.h"
#include "SR_GameServer/TJ_PremiumKeeper.h"
#include "SR_GameServer/TJ_CharParamKeeper.h"

#include <string.h>
#include <time.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/TimeSpan.h"            // CDateTime, CTimeSpan
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AsyncQuery.h"          // AQ_BrutalQuery
#include "SR_GameServer/AsyncQuery_TimedJob.h"          // TimedJob_GetRecordID
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"     // GObjPC_Disconnect
#include "SR_GameServer/ZoeZoeRnd.h"
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GSkillObject.h"        // Buff_End, SkillParamBlock_New
#include "SR_GameServer/SkillData.h"
#include "SR_GameServer/skill/SkillGlobal.h"         // EngageSkill, SKILLPTR_*

namespace
{

// The answer 0x3206 of sub_653560: {category, 2, result WORD, job ID}.
const WORD MSG_SERVICE_ENTRY_ACK = 0x3206;

void SendServiceEntryAck(CTimedJobManager* pPeer, CMsg* pMsg, BYTE byCategory, WORD wResult,
                         int nJobID)
{
    BYTE byTwo = 2;
    pMsg->WriteBytes(&byCategory, 1);
    pMsg->WriteBytes(&byTwo, 1);
    pMsg->WriteBytes(&wResult, 2);
    pMsg->WriteBytes(&nJobID, 4);
    pPeer->SendMsg(pMsg);
}

}  // namespace

// sub_653560: the record's slots 27 (job ID) then 26 (category) are read before the writes.
int CTJ_PremiumKeeper::OnServiceEntryReq(BYTE byValue)
{
    ITimedJobCommonData* pRecord = (ITimedJobCommonData*)m_pRecord;
    BYTE byCurrent = (BYTE)pRecord->GetData4();
    if (pRecord->GetData2() == 0)
    {
        m_f1C = 0.0f;
        m_dw20 = 0;
        CMsg* pMsg = m_pPeer->AllocMsg(MSG_SERVICE_ENTRY_ACK);
        if (!pMsg)
            return 0;
        int nJobID = pRecord->GetJobID();
        BYTE byCategory = pRecord->GetCategory();
        SendServiceEntryAck(m_pPeer, pMsg, byCategory, 0, nJobID);
        return 0;
    }

    if (byValue > 1 || byValue == byCurrent)
    {
        GObjPC_Disconnect((CGObjPC*)m_pOwner, 4);
        return 0;
    }

    WORD wResult;
    if (((CGObjPC*)m_pOwner)->GetTeleportState() == 1)
        wResult = 0x18FC;
    else if (byValue == 0 && Slot15())
        wResult = 0x18FB;
    else
    {
        m_dw20 = 1;
        return 1;
    }

    m_dw20 = 0;
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_SERVICE_ENTRY_ACK);
    if (!pMsg)
        return 0;
    int nJobID = pRecord->GetJobID();
    BYTE byCategory = pRecord->GetCategory();
    SendServiceEntryAck(m_pPeer, pMsg, byCategory, wResult, nJobID);
    return 0;
}

// sub_653510
BOOL CTJ_PremiumKeeper::IsBonusTime()
{
    return Slot15() && ((ITimedJobCommonData*)m_pRecord)->GetData2();
}
