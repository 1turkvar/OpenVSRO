#include "BSLib/thread/ScriptState.h"

#include <stdio.h>
#include <stdlib.h>
#include <string>

CScriptState g_EventScriptState;    // 0xD67548

// sub_976650
void CScriptState::Open()
{
    if (m_pMainState == NULL)
    {
        lua_State* L = luaL_newstate();
        m_pMainState = L;
        m_pState = L;
    }
}

// 0x976640
void CScriptState::Close()
{
    lua_close(m_pState);
}

// sub_976C20
bool CScriptState::Register(lua_CFunction fn, const char* pszName)
{
    lua_pushcclosure(m_pMainState, fn, 0);
    lua_setfield(m_pMainState, LUA_GLOBALSINDEX, pszName);
    return true;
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
