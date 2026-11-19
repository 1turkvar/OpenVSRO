#include "ShardManager/ClientManager.h"

CClientManager* g_pClientManager;

C_ASSERT(FIELD_OFFSET(CClientManager, m_UserPool) == 0x60);
C_ASSERT(FIELD_OFFSET(CClientManager, m_hmapUserByJID) == 0xBC);
C_ASSERT(FIELD_OFFSET(CClientManager, m_hmapUserByName) == 0xE4);
C_ASSERT(FIELD_OFFSET(CClientManager, m_hmapUserByCharID) == 0x10C);
C_ASSERT(FIELD_OFFSET(CClientManager, m_setUser) == 0x134);
C_ASSERT(sizeof(CClientManager) == 0x140);

CClientManager::CClientManager()
{
    if (g_pClientManager)
        BSAssertFail();
    g_pClientManager = this;
}
