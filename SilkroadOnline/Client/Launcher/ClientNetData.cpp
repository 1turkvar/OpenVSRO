#include "Launcher/ClientNetData.h"

#include <string.h>

CClientNetData* g_pClientNetData;

CClientNetData::CClientNetData()
{
    m_byLocale = 0;
    m_dwVersion = 0;
    m_dwSessionID = 0;
    m_bConnecting = 0;
    m_dwLocalIP = 0;
    m_dw21C = 0;
    m_wPeerParam = 0;
    m_bySelfSlot = 0;
    m_pPairTable = new PEER_PAIR_TABLE;
    memset(&m_ServerAddr, 0, sizeof(m_ServerAddr));
    m_ServerAddr.sin_family = AF_INET;
}

CClientNetData::~CClientNetData()
{
    for (ClientNoticeVector::iterator it = m_vecNotices.begin(); it != m_vecNotices.end();
         ++it)
    {
        if (*it)
            delete *it;
    }
    m_vecNotices.clear();

    if (m_listFarms.size())
    {
        for (ClientFarmList::iterator it = m_listFarms.begin(); it != m_listFarms.end(); ++it)
        {
            if (*it)
                delete *it;
        }
        m_listFarms.clear();
    }

    if (m_listShards.size())
    {
        for (ClientShardList::iterator it = m_listShards.begin(); it != m_listShards.end(); ++it)
        {
            if (*it)
                delete *it;
        }
        m_listShards.clear();
    }

    if (m_listPatchFiles.size())
    {
        for (ClientPatchFileList::iterator it = m_listPatchFiles.begin();
             it != m_listPatchFiles.end(); ++it)
        {
            delete *it;
        }
        m_listPatchFiles.clear();
    }

    if (m_pPairTable)
    {
        delete m_pPairTable;
        m_pPairTable = NULL;
    }
}
