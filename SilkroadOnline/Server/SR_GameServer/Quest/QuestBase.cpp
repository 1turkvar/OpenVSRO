#include "SR_GameServer/QuestScriptLua.h"

#include <stdio.h>
#include <stdlib.h>

#include <string.h>
#include <string>

#include "BSLib/BSDebug.h"
#include "BSLib/thread/ScriptState.h"             // g_QuestScriptState
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/Quest/NormalEvent.h"

// sub_869B60 (chunk 60; the same code as the event scripts' sub_930820 in NormalEvent.cpp).
// BUG(GS-2391): the find handle is never closed (no FindClose), on every path.
int QuestScript_LoadFiles()
{
    std::string strPath;
    strPath.assign("./Script/VIETNAM/", 0x11);
    strPath.append("*.sct", 5);
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA(strPath.c_str(), &findData);
    if (hFind != INVALID_HANDLE_VALUE)
    {
        strPath.assign("./Script/VIETNAM/", 0x11);
        strPath.append(findData.cFileName, strlen(findData.cFileName));
        if (!g_QuestScriptState.DoFile(strPath.c_str()))
        {
            BSAssertFail();
            return 0;
        }
        while (FindNextFileA(hFind, &findData))
        {
            strPath.assign("./Script/VIETNAM/", 0x11);
            strPath.append(findData.cFileName, strlen(findData.cFileName));
            if (!g_QuestScriptState.DoFile(strPath.c_str()))
            {
                BSAssertFail();
                return 0;
            }
        }
    }
    return 1;
}

// sub_86BA00
int LuaSetRealTime(lua_State* L)
{
    g_pQuestScriptData->m_Block.m_dwFlags |= 0x100000;
    return 0;
}

// sub_86CCB0
int LuaTerminateQuestMenu(lua_State* L)
{
    g_pQuestScriptData->m_Block.m_pPlayer->TerminateMenu();
    return 0;
}

