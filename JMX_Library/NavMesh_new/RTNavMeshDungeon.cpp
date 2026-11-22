#include "NavMesh_new/RTNavMeshDungeon.h"

void CRTNavMeshDungeon::SetDungeonID(WORD wDungeonID)
{
    m_wDungeonID = wDungeonID;
    if (wDungeonID == DUNGEON_ID_NONE)
    {
        m_vec28.erase(m_vec28.begin(), m_vec28.end());
        m_set38.clear();
    }
}

DWORD CRTNavMeshDungeon::GetValue7C(size_t nIndex)
{
    return m_vec7C.at(nIndex);
}
