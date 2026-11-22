#pragma once

#include <windows.h>

#include <map>

// GM levels (SR_ShardManager: static object 0x89bd14, g_pGMLevelManager 0x8a894c; SR_GameServer:
// g_pGMLevelManager 0xD6AA1C): the certification IP groups "SR_GM_Lvl1".."SR_GM_Lvl6" and the
// level each GM command needs. The singleton accessors live in the modules (SR_ShardManager\
// GMLevelManager.h, SR_GameServer\CmdSrcNet.h).

typedef std::map<WORD, BYTE> GMCommandLevelMap;

class CGMLevelManager
{
public:
    // CGMLevelManager::StaticInit (0x61b880) / StaticDestroy (0x61b8f0)
    CGMLevelManager();
    ~CGMLevelManager();

    // 0x61b9a0 (CShardManager::vf11): the IP groups and the command table.
    void Init();
    // 0x61be30 (SR_GameServer 0x82a0e0): the highest level N (6..1) whose SR_GM_LvlN value is in
    // the privileged-IP group with the low byte of dwIP as its ID, 0 for none.
    BYTE FindGMLevelByIP(DWORD dwIP);
    // CGMLevelManager_HasGMLevelForIP (0x61be20; SR_GameServer 0x82a060, the security level of
    // a command source in al)
    BOOL HasGMLevelForIP(DWORD dwIP)
    {
        return FindGMLevelByIP(dwIP) != 0;
    }
    // SR_GameServer 0x82a070 (manager in edi): FALSE for a command without a level, else whether
    // the level of bySecLevel reaches it (game server only, defined in SR_GameServer\CmdSrcNet.cpp).
    BOOL HasCommandLevel(WORD wCommand, BYTE bySecLevel);

public:
    DWORD               m_adwIPGroup[6];    // +00 SR_GM_Lvl1..6
    GMCommandLevelMap   m_mapCommandLevel;  // +18 GM command ID -> level
};

C_ASSERT(FIELD_OFFSET(CGMLevelManager, m_mapCommandLevel) == 0x18);

extern CGMLevelManager* g_pGMLevelManager;
