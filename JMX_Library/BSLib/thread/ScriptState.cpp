#include "BSLib/thread/ScriptState.h"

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
