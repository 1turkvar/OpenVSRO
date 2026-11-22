// GObjPC_StatPoints.cpp: the stat point requests of a player (strength 0xB050, intellect
// 0xB051) and the investment of stat points.

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_Exp.h"
#include "SR_GameServer/Object/GObjPC_Requests.h"
#include "SR_GameServer/GParamKeeper.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/LogBuilder.h"

namespace
{

const WORD MSG_STR_POINT_ACK        = 0xB050;
const WORD MSG_INT_POINT_ACK        = 0xB051;
const WORD STAT_POINT_ERR_NONE_LEFT = 0x7406;

// The parameter keeper entries of the two stats.
const int  PARAM_STRENGTH           = 1;
const int  PARAM_INTELLECT          = 2;

inline CInstancePC* PCRecord(CGObjPC* pPC)
{
    return (CInstancePC*)pPC->m_pRecord;
}

// The common body of both requests: one point into the stat, the log (operation 24 / 25 with
// the new stat and the points left) and {1}, or {2, 0x7406}; then the backup (0x80).
void InvestOnePoint(CGObjPC* pPC, WORD wAck, int nStr, int nInt, BYTE byLogOperation)
{
    CMsg* pAck = pPC->AllocMsgForPeer(wAck);
    BYTE byResult;
    if (GObjPC_InvestStatPoints(nStr, pPC, nInt) == 1)
    {
        CInstancePC* pRecord = PCRecord(pPC);
        WORD wStat = nStr ? (WORD)pRecord->Strength : (WORD)pRecord->Intellect;
        GetSingleton_CLogBuilder()->LogChar(NULL, pPC, byLogOperation, wStat,
                                            (WORD)pRecord->RemainStatPoint);
        byResult = 1;
        pAck->WriteBytes(&byResult, 1);
    }
    else
    {
        WORD wError = STAT_POINT_ERR_NONE_LEFT;
        byResult = 2;
        pAck->WriteBytes(&byResult, 1);
        pAck->WriteBytes(&wError, 2);
    }
    pPC->SendMsgToPeer(pAck);
    pPC->BackupData(0x80, 0);
}

} // namespace

// The points come from RemainStatPoint (0 when there are none or too few; negative arguments
// assert); each stat is written to the record and to the parameter keeper, then the character
// stats are sent (slot 334). 1 on success.
int GObjPC_InvestStatPoints(int nStr, CGObjPC* pPC, int nInt)
{
    if (nStr < 0 || nInt < 0)
        BSAssertFail();
    short sPoints = PCRecord(pPC)->RemainStatPoint;
    if (!sPoints || sPoints < nStr + nInt)
        return 0;
    if (nStr)
    {
        sPoints = (short)(sPoints - nStr);
        if (sPoints < 0)
            BSAssertFail();
        PCRecord(pPC)->SetColumn(&InstancePCData::RemainStatPoint, sPoints);
        PCRecord(pPC)->SetColumn(&InstancePCData::Strength,
                                 (short)(nStr + PCRecord(pPC)->Strength));
        ParamKeeper_SetEntry(PARAM_STRENGTH, &pPC->m_Param, 0, NULL,
                             (float)(WORD)PCRecord(pPC)->Strength);
    }
    if (nInt)
    {
        sPoints = (short)(sPoints - nInt);
        if (sPoints < 0)
            BSAssertFail();
        PCRecord(pPC)->SetColumn(&InstancePCData::RemainStatPoint, sPoints);
        PCRecord(pPC)->SetColumn(&InstancePCData::Intellect,
                                 (short)(nInt + PCRecord(pPC)->Intellect));
        ParamKeeper_SetEntry(PARAM_INTELLECT, &pPC->m_Param, 0, NULL,
                             (float)(WORD)PCRecord(pPC)->Intellect);
    }
    pPC->SendCharStats();
    return 1;
}

void GObjPC_OnStrPointReq(CGObjPC* pPC, CMsg* /*pMsg*/)
{
    InvestOnePoint(pPC, MSG_STR_POINT_ACK, 1, 0, 24);
}

void GObjPC_OnIntPointReq(CGObjPC* pPC, CMsg* /*pMsg*/)
{
    InvestOnePoint(pPC, MSG_INT_POINT_ACK, 0, 1, 25);
}
