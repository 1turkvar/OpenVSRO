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
    m_w240 = 0;
    m_bySelfSlot = 0;
    m_pPairTable = new PEER_PAIR_TABLE;
    memset(&m_ServerAddr, 0, sizeof(m_ServerAddr));
    m_ServerAddr.sin_family = AF_INET;
}

CClientNetData::~CClientNetData()
{
    for (ClientServerEntryVector::iterator it = m_vecServers.begin(); it != m_vecServers.end();
         ++it)
    {
        if (*it)
            delete *it;
    }
    m_vecServers.clear();

    if (m_listE8.size())
    {
        for (ClientIDNameList::iterator it = m_listE8.begin(); it != m_listE8.end(); ++it)
        {
            if (*it)
                delete *it;
        }
        m_listE8.clear();
    }

    if (m_listF4.size())
    {
        for (ClientIDNameList::iterator it = m_listF4.begin(); it != m_listF4.end(); ++it)
        {
            if (*it)
                delete *it;
        }
        m_listF4.clear();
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
