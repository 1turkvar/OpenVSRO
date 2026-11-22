#include "SR_GameServer/GObjPC.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RecordT.h"
#include "SR_GameServer/LogBuilder.h"
#include "SR_GameServer/GObjPCState.h"

// GObjPC_Gold.cpp: the gold (slot 91) and the skill points (slot 93) of a player, the stat
// update 0x304E, the two fixed gold fees of the guild / training camp parts and the guild master
// check (slot 142).

namespace
{

inline CInstancePC* PCRecord(CInstanceObj* pRecord)
{
    return (CInstancePC*)pRecord;
}

} // namespace

// sub_4E3FB0 (player in edi; kind, value pushed; CGObjPC::vf201, vf91, vf93, sub_4E4D00): 0x304E
// with the kind and: 1 the gold of the record and the low byte of the value, 2 the skill points
// and the low byte, 3 the stat points, 4 the hwan count and the value, 16 the value; another
// kind is asserted (the kind byte alone is sent).
void GObjPC_SendStatUpdate(CGObjPC* pPC, BYTE byKind, DWORD dwValue)
{
    BYTE byValue = (BYTE)dwValue;
    CMsg* pMsg = pPC->AllocMsgForPeer(0x304E);
    pMsg->WriteBytes(&byKind, 1);
    CInstancePC* pRecord = PCRecord(pPC->m_pRecord);
    switch (byKind)
    {
    case 1:
        pMsg->WriteBytes(&pRecord->RemainGold, 8);
        pMsg->WriteBytes(&byValue, 1);
        break;
    case 2:
        pMsg->WriteBytes(&pRecord->RemainSkillPoint, 4);
        pMsg->WriteBytes(&byValue, 1);
        break;
    case 3:
        pMsg->WriteBytes(&pRecord->RemainStatPoint, 2);
        break;
    case 4:
        pMsg->WriteBytes(&pRecord->RemainHwanCount, 1);
        pMsg->WriteBytes(&dwValue, 4);
        break;
    case 16:
        pMsg->WriteBytes(&dwValue, 4);
        break;
    default:
        BSAssertFail();
        break;
    }
    pPC->SendMsgToPeer(pMsg);
}

// CGObjPC::vf91 (0x4E4B60): the gold of the record (a negative value counts as 0) changes by
// nAmount, at least 0 (group 3); nArg3 1 sends 0x304E kind 1 with nArg4. A reason (low byte)
// with more than 100000 either way, or the reasons 0x13 .. 0x15, writes an _LogItem 0x50. 0 for
// an amount of 0; the original leaves eax otherwise (here TRUE).
BOOL CGObjPC::OffsetGold(__int64 nAmount, int nReason, int nArg3, int nArg4)
{
    if (!nAmount)
        return FALSE;
    CInstancePC* pRecord = PCRecord(m_pRecord);
    __int64 nGold = pRecord->RemainGold;
    if (nGold < 0)
        nGold = 0;
    nGold += nAmount;
    if (nGold < 0)
        nGold = 0;
    DBRecord_SetColumn(pRecord, CInstancePC::s_TableInfo, pRecord->RemainGold, nGold, 3);
    if (nArg3 == 1)
        GObjPC_SendStatUpdate(this, 1, (DWORD)nArg4);
    BYTE byReason = (BYTE)nReason;
    if (byReason)
    {
        if ((unsigned __int64)(nAmount + 100000) > 200000 || byReason == 0x13 ||
            byReason == 0x14 || byReason == 0x15)
        {
            GetSingleton_CLogBuilder()->LogItem(this, NULL, 0x50, 0xFE, 0xFE, byReason, nAmount,
                                                NULL, NULL, 0);
        }
    }
    return TRUE;
}

// CGObjPC::vf93 (0x4E4C60): the skill points of the record (a negative value asserted) change by
// the amount; a result below 0 takes the points to 0 (group 4). 0x304E kind 2 with the low byte
// of dwArg2 follows. FALSE for an amount of 0; the original leaves eax otherwise (here TRUE).
BOOL CGObjPC::OffsetSkillPoint(DWORD dwArg1, DWORD dwArg2)
{
    int nAmount = (int)dwArg1;
    if (!nAmount)
        return FALSE;
    CInstancePC* pRecord = PCRecord(m_pRecord);
    int nPoints = pRecord->RemainSkillPoint;
    if (nPoints < 0)
        BSAssertFail();
    int nSum = nPoints + nAmount;
    // BUG(GS-675): the overflow clamp compares a 32-bit sum with 0x7FFFFFFF (never above it), so
    // an overflowing gain makes the sum negative and the points become 0.
    if (nSum > 0x7FFFFFFF)
        nAmount = nSum - 0x7FFFFFFF;
    else if (nSum < 0)
        nAmount = -nPoints;
    nPoints += nAmount;
    if (nPoints < 0)
    {
        BSAssertFail();
        nPoints = 0;
    }
    DBRecord_SetColumn(pRecord, CInstancePC::s_TableInfo, pRecord->RemainSkillPoint, nPoints, 4);
    GObjPC_SendStatUpdate(this, 2, (BYTE)dwArg2);
    return TRUE;
}

// sub_4E4140 (player in esi; sub_5C8BF0): 500000 gold (reason 4), then slot 157 (0x80, 0).
void GObjPC_PayGold500000(CGObjPC* pPC)
{
    pPC->OffsetGold(-500000, 4, 1, 0);
    pPC->BackupData(0x80, 0);
}

// sub_4E4650 (player in esi; sub_5DFCC0): 100000 gold (reason 0x16), then slot 157 (0x80, 0).
void GObjPC_PayGold100000(CGObjPC* pPC)
{
    pPC->OffsetGold(-100000, 0x16, 1, 0);
    pPC->BackupData(0x80, 0);
}

// CGObjPC::vf142 (0x4E4B30): 1 when the player is the master of his guild (the CharID +0x1C of
// the guild's record +8 is his ID); 0 without a guild.
int CGObjPC::CompareMyAndGuildMaster()
{
    BYTE* pGuild = (BYTE*)m_pGuildMember;
    if (!pGuild)
        return 0;
    const BYTE* pRecord = *(const BYTE* const*)(pGuild + 8);
    return (DWORD)GetID64() == *(const DWORD*)(pRecord + 0x1C);
}
