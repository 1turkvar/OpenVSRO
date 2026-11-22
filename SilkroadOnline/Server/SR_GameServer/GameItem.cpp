#include "SR_GameServer/GameItem.h"

CDBRecord* DBRecord_Clone(CDBRecord* pRecord)
{
    if (!pRecord->GetTableInfo()->m_pTable)
        return NULL;
    CDBRecord* pCopy = pRecord->GetTableInfo()->m_pTable->CreateRecord();
    pRecord->CopyTo(pCopy);
    return pCopy;
}
