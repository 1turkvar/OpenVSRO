#include "GameServer/Messenger.h"

#include "BSNet/Msg.h"

void Memo::WriteToMsg(CMsg* pMsg) const
{
    *pMsg << m_pRecord->FromCharName.c_str();
    pMsg->WriteBytes(&m_pRecord->RefObjID, 4);
    pMsg->WriteBytes(&m_dwNo, 4);
    pMsg->WriteBytes(&m_pRecord->Status, 1);
}
