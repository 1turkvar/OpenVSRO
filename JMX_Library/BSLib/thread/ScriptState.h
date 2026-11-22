#pragma once

#include <string>

#include <winsock2.h>
#include <windows.h>

// ScriptState.h: CScriptState (8 bytes), the Lua state the quest scripts (0xD23718) and the event
// scripts (0xD67548) run in, and the few Lua 5.1 entry points the game server calls.
//
// Lua 5.1 is linked statically into the original (0x9C1460 .. 0x9DC3B9, library code). The tree
// has no lua.h yet; the declarations below are the Lua 5.1 C API ones.

struct lua_State;
typedef int (*lua_CFunction)(lua_State* L);

#define LUA_GLOBALSINDEX    (-10002)

extern "C"
{
    lua_State*  luaL_newstate(void);
    void        lua_close(lua_State* L);
    void        lua_pushcclosure(lua_State* L, lua_CFunction fn, int n);
    void        lua_setfield(lua_State* L, int idx, const char* k);
}

class CScriptState
{
public:
    // sub_976650 (state in esi): the state is made once (luaL_newstate, inlined in the original:
    // lua_newstate with the default allocator, then the panic function sub_9C2680 stored in the
    // global state +0x58). Both members point to it. No caller reads eax.
    void Open();

    // 0x976640 (__cdecl, only for the event scripts' state 0xD67548: the object is a constant
    // in the original): lua_close of m_pState. Members stay as they are. No caller reads eax.
    void Close();

    // sub_976C20 (function in eax, state in ebx, name in edi): lua_register of the function
    // under the name into the main state. Returns 1 (mov al, 1; the upper bytes of eax are what
    // lua_setfield left).
    bool Register(lua_CFunction fn, const char* pszName);

    lua_State*  m_pMainState;   // +00
    lua_State*  m_pState;       // +04
};

C_ASSERT(sizeof(CScriptState) == 8);

// 0xD67548: the event scripts' state (zero-filled, no initializer or destructor in the original).
extern CScriptState g_EventScriptState;

// sub_976670: the script file of a path: <drive><dir><name>.LUA when it exists, else
// <drive><dir><name>.sct.
std::string ScriptState_ResolveFileName(const char* pszFullPath);
