#include "ServerCommon/TableKeeper.h"

// Provided by SM_main4 (ShardManager\ShardDBQueries.cpp of sm-main): CDBObjectList_DetachAndClear
// (0x40a7e0) frees every record of the list to pTable and clears it.
void CDBObjectList_DetachAndClear(CDBRecordList* pList, CDBTable* pTable);

CTableKeeper::CTableKeeper()
    : m_pSession(NULL)
{
}

CTableKeeper::~CTableKeeper()
{
    DeleteAllTables();
}

BOOL CTableKeeper::Init(CDBSessionMgr* pSession, unsigned int nCount)
{
    if (!pSession)
        BSAssertFail();
    m_pSession = pSession;
    m_vecTables.resize(nCount);
    for (std::vector<CDBTable*>::iterator it = m_vecTables.begin(); it != m_vecTables.end(); ++it)
        *it = NULL;
    return TRUE;
}

BOOL CTableKeeper::LoadAllTables(RefTableVector& vecEntries)
{
    vecEntries.resize(m_vecTables.size());
    for (RefTableVector::iterator it = vecEntries.begin(); it != vecEntries.end(); ++it)
        *it = NULL;

    for (unsigned int i = 0; i < m_vecTables.size(); ++i)
    {
        if (!m_vecTables[i])
            continue;
        RefTableEntry* pEntry = new RefTableEntry;
        pEntry->m_pTable = m_vecTables.at(i);
        vecEntries.at(i) = pEntry;
        if (!m_vecTables.at(i)->SelectAll(0, &vecEntries.at(i)->m_listRows))
        {
            BSMessageBoxPrintf("DBTable Loading Failed: %s",
                               TableKeeper_GetTableName(m_vecTables.at(i)));
            return FALSE;
        }
    }
    return TRUE;
}

void CTableKeeper::DeleteAllTables()
{
    for (unsigned int i = 0; i < m_vecTables.size(); ++i)
    {
        if (m_vecTables[i])
        {
            delete m_vecTables.at(i);
            m_vecTables.at(i) = NULL;
        }
    }
    m_vecTables.clear();
}

void RefTableEntry_Delete(RefTableEntry* pEntry)
{
    if (pEntry->m_listRows.size())
    {
        CDBObjectList_DetachAndClear(&pEntry->m_listRows, pEntry->m_pTable);
        if (pEntry->m_listRows.size())
            BSAssertFail();
    }
    delete pEntry;
}

void RefTableVector_DeleteAll(CReferenceData* pData)
{
    RefTableVector& vecEntries = *pData->m_pTables;
    for (unsigned int i = 0; i < vecEntries.size(); ++i)
    {
        if (vecEntries.at(i))
        {
            RefTableEntry* pEntry = vecEntries.at(i);
            if (pEntry)
                RefTableEntry_Delete(pEntry);
        }
    }
    vecEntries.clear();
    pData->m_pTables = NULL;
}
