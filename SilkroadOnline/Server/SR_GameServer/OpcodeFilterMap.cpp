#include "SR_GameServer/CmdSrcNet.h"

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "SR_GameServer/GameServerExtern.h"

CCmdSrcNet* CCmdDispatcher::Remove(DWORD dwJID)
{
    CCmdSrcNet* pSource = NULL;
    CmdSrcNetMap::iterator it = m_mapSource.find(dwJID);
    if (it != m_mapSource.end())
    {
        pSource = it->second;
        m_mapSource.erase(it);
    }
    return pSource;
}
