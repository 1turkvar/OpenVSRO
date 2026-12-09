#pragma once

#include <windows.h>

#include <string>

#include "BSLib/BSDebug.h"

// The game server's own pointer to the reference data object (0xD6AA14; ReferenceData.cpp sets
// it from g_pReferenceData, the same CReferenceData). Shared code that only the game server
// links (RefItemDrop.cpp) reaches it through this header, so that it includes no SR_GameServer
// header.
class CReferenceData;

extern CReferenceData* g_pGameReferenceData;        // 0xD6AA14 (ReferenceData.cpp)

// sub_404CA0 (inlined in most callers): asserts when there is no object.
inline CReferenceData* GetSingleton_CGameReferenceData()
{
    if (!g_pGameReferenceData)
        BSAssertFail();
    return g_pGameReferenceData;
}

// Provided by the game server (GameTime.cpp, sub_426760; declared in its GameExtern.h too): the
// reference object of the code name, NULL without one.
const BYTE* GameReferenceData_FindObjByCodeName(CReferenceData* pRef,
                                                const std::string& strCodeName);
