#include "SR_GameServer/GPackageItem.h"

#include <string.h>

#include <string>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/GameConfig.h"          // g_bWinterEvent2009
#include "SR_GameServer/GameExtern.h"          // g_pManager_D6A9B4, GameReferenceData_FindObjByCodeName
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGameReferenceData

// sub_6159E0
BOOL CManager_D6A9B4::HasRefObj(DWORD dwRefObjID)
{
    for (std::vector<AI_SPAWN_ENTRY*>::iterator it = m_vecEntry.begin(); it != m_vecEntry.end();
         ++it)
    {
        if ((*it)->dwRefObjID == dwRefObjID)
            return TRUE;
    }
    return FALSE;
}

// sub_615A20
WORD CManager_D6A9B4::GetFixedDamage(DWORD dwRefObjID)
{
    for (std::vector<AI_SPAWN_ENTRY*>::iterator it = m_vecEntry.begin(); it != m_vecEntry.end();
         ++it)
    {
        if ((*it)->dwRefObjID == dwRefObjID)
            return (*it)->wFixedDamage;
    }
    return 0;
}

// sub_6156F0
CManager_D6A9B4::CManager_D6A9B4()
{
    if (g_pManager_D6A9B4)
        BSAssertFail();
    g_pManager_D6A9B4 = this;
}

// sub_615760
CManager_D6A9B4::~CManager_D6A9B4()
{
    Clear();
    // The vector frees its buffer.
    g_pManager_D6A9B4 = NULL;
}

// sub_615860
void CManager_D6A9B4::Clear()
{
    for (std::vector<AI_SPAWN_ENTRY*>::iterator it = m_vecEntry.begin(); it != m_vecEntry.end();
         ++it)
    {
        operator delete(*it);
    }
    m_vecEntry.clear();
}

// sub_6159A0
BOOL CManager_D6A9B4::HasKey(DWORD dwKey)
{
    for (std::vector<AI_SPAWN_ENTRY*>::iterator it = m_vecEntry.begin(); it != m_vecEntry.end();
         ++it)
    {
        if ((*it)->dw00 == dwKey)
            return TRUE;
    }
    return FALSE;
}

// sub_6158D0
BOOL CManager_D6A9B4::AddEntry(AI_SPAWN_ENTRY* pEntry)
{
    if (!pEntry)
    {
        BSAssertFail();
        return FALSE;
    }
    if (HasKey(pEntry->dw00) == TRUE)
        return FALSE;
    m_vecEntry.push_back(pEntry);
    return TRUE;
}

// sub_615B20
BOOL AISpawnEntry_InitSnowman(AI_SPAWN_ENTRY* pEntry, float fWeight)
{
    const BYTE* pRef;
    {
        std::string strCodeName("MOB_EV_WINTER_SNOWMAN");
        pRef = GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(),
                                                   strCodeName);
    }
    if (!pRef)
        return BSAssertFail();
    pEntry->fWeight = fWeight;
    pEntry->dwEnabled = 1;
    pEntry->dw00 = 20000;
    pEntry->dw08 = 1;
    *(DWORD*)&pEntry->wFixedDamage = 1;         // the WORDs +1C / +1E as one DWORD
    pEntry->dw20 = 1;
    pEntry->dwKind = 1;
    *(DWORD*)&pEntry->byKind = 0;               // +18 .. +1B
    pEntry->dwRefObjID = *(const DWORD*)(pRef + 8);
    return TRUE;
}

// sub_615910
BOOL CManager_D6A9B4::AddSnowmanEntry(float fWeight)
{
    AI_SPAWN_ENTRY* pEntry = (AI_SPAWN_ENTRY*)operator new(sizeof(AI_SPAWN_ENTRY));
    if (pEntry)
    {
        memset(pEntry, 0, sizeof(AI_SPAWN_ENTRY));
        AISpawnEntry_InitSnowman(pEntry, fWeight);
    }
    return AddEntry(pEntry);
}

// sub_6157E0
void CManager_D6A9B4::Initialize()
{
    m_vecEntry.clear();
    if (g_bWinterEvent2009 == 1 && !AddSnowmanEntry(50.0f))
    {
        LogPrintf(0x2000001, "Failed to InsertNewSpawnData(). Winter event 2009");
        BSAssertFail();
    }
}
