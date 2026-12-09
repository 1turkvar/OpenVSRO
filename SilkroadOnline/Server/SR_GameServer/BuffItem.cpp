#include "SR_GameServer/BuffItem.h"

#include <time.h>
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"        // ITimedJobCommonData
#include "SR_GameServer/TJ_CharParamKeeper.h"

// ---------------------------------------------------------------------------------------------
// CBuffItem (chunk 67): the messages 0x315C (start), 0x315D (every period of m_f04) and 0x315E
// (end) carry the job ID, the seconds left (CTimedJob::GetRemainSeconds) and Data2.

namespace
{

const WORD MSG_BUFF_ITEM_START          = 0x315C;

const WORD MSG_BUFF_ITEM_UPDATE         = 0x315D;

const WORD MSG_BUFF_ITEM_END            = 0x315E;

// {job ID, seconds left, Data2} of a buff item message.
void WriteBuffItemState(CMsg* pMsg, ITimedJobCommonData* pRecord)
{
    int nData2 = pRecord->GetData2();
    int nRemain = CTimedJob::GetRemainSeconds(pRecord->GetTimeToKeep(), (int)time(NULL));
    int nJobID = pRecord->GetJobID();
    pMsg->WriteBytes(&nJobID, 4);
    pMsg->WriteBytes(&nRemain, 4);
    pMsg->WriteBytes(&nData2, 4);
}

} // namespace

// CBuffItem::ctor (0x6544B0): the base's constructor, then the vftable.
CBuffItem::CBuffItem()
{
}

// CBuffItem::dtor (0x654530, scalar deleting vf00 0x654510): the vftable only.
CBuffItem::~CBuffItem()
{
}

// CBuffItem::vf01. The message is sent also when none was allocated (BUG(GS-2530)). eax: the
// send's result in the binary (the callers ignore it).
int CBuffItem::Slot01()
{
    CMsg* pMsg = AllocMsg(MSG_BUFF_ITEM_START);
    if (pMsg)
        WriteBuffItemState(pMsg, m_pJob->GetRecord());
    SendMsg(pMsg);
    return 0;
}

// CBuffItem::vf02: the base adds the time; a full period of m_f04 is taken off and reported.
void CBuffItem::AddValue(float fValue)
{
    CCompositeItemWork::AddValue(fValue);
    if (m_f04 <= m_fValue)
    {
        m_fValue = m_fValue - m_f04;
        CMsg* pMsg = AllocMsg(MSG_BUFF_ITEM_UPDATE);
        if (pMsg)
            WriteBuffItemState(pMsg, m_pJob->GetRecord());
        SendMsg(pMsg);                                      // BUG(GS-2530)
    }
}

// CBuffItem::vf03: the base's Reset, then m_fValue 0.
void CBuffItem::Reset()
{
    CCompositeItemWork::Reset();
    m_fValue = 0.0f;
}

// CBuffItem::vf04: {job ID, Data2}; sent also when none was allocated (BUG(GS-2530)).
int CBuffItem::Slot04()
{
    CMsg* pMsg = AllocMsg(MSG_BUFF_ITEM_END);
    if (pMsg)
    {
        ITimedJobCommonData* pRecord = m_pJob->GetRecord();
        int nData2 = pRecord->GetData2();
        int nJobID = pRecord->GetJobID();
        pMsg->WriteBytes(&nJobID, 4);
        pMsg->WriteBytes(&nData2, 4);
    }
    SendMsg(pMsg);
    return 0;
}
