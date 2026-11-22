#include "SR_GameServer/QuestScriptLua.h"

#include <stdio.h>
#include <stdlib.h>

#include "SR_GameServer/GObj.h"
#include "SR_GameServer/Quest/QuestScriptData.h"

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

// sub_976670. Drive 3, the other parts 0x100 characters (_splitpath_s). Each name is built as
// ((drive + directory) + file name) + extension; the second one is assigned into the result.
std::string ScriptState_ResolveFileName(const char* pszFullPath)
{
    char szDrive[4];
    char szDir[256];
    char szFilename[256];
    char szExt[256];
    _splitpath_s(pszFullPath, szDrive, 3, szDir, 0x100, szFilename, 0x100, szExt, 0x100);

    std::string strPath = std::string(szDrive) + szDir + szFilename + ".LUA";
    FILE* pFile;
    fopen_s(&pFile, strPath.c_str(), "r");
    if (!pFile)
    {
        strPath = std::string(szDrive) + szDir + szFilename + ".sct";
        fopen_s(&pFile, strPath.c_str(), "r");
        if (!pFile)
            return strPath;
    }
    fclose(pFile);
    return strPath;
}
