#include "SR_GameServer/Manager_D6A9B0.h"

#include "BSLib/BSDebug.h"
#include "ServerCommon/ByteStream.h"
#include "SR_GameServer/PCClientConfig.h"        // g_PCDataStream

// sub_6149E0
void CManager_D6A9B0::WriteToPCDataStream()
{
    DWORD dwCount = 0;
    for (std::map<DWORD, void*>::iterator it = m_map.begin(); it != m_map.end(); ++it)
    {
        if (it->second)
            ++dwCount;
    }
    if (dwCount > 0xFF)
        BSAssertFail();
    g_PCDataStream.Write<BYTE>((BYTE)dwCount);
    for (std::map<DWORD, void*>::iterator it = m_map.begin(); it != m_map.end(); ++it)
    {
        if (it->second)
            g_PCDataStream.Write<DWORD>(it->first);
    }
}
