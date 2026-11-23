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
#define LUA_MULTRET         (-1)

extern "C"
{
    lua_State*  luaL_newstate(void);
    void        lua_close(lua_State* L);
    void        lua_pushcclosure(lua_State* L, lua_CFunction fn, int n);
    void        lua_setfield(lua_State* L, int idx, const char* k);
    int         luaL_loadfile(lua_State* L, const char* filename);              // sub_9C2360
    int         lua_pcall(lua_State* L, int nargs, int nresults, int errfunc);
    const char* luaL_checklstring(lua_State* L, int narg, size_t* l);
    int         luaopen_base(lua_State* L);
    int         luaopen_string(lua_State* L);                                   // sub_9C7110
    int         luaopen_table(lua_State* L);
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

    // sub_976A30 (__thiscall, path pushed; chunk 60): the script file of the path
    // (ScriptState_ResolveFileName: .LUA, else .sct) is loaded (luaL_loadfile) and run
    // (lua_pcall inlined: no arguments, LUA_MULTRET, no error function) in the main state.
    // true when both succeed (al 1), else false.
    bool DoFile(const char* pszFullPath);
    // sub_976B70 (state in eax, text in edi; Provided by chunk 73): the text is run in the main
    // state (CBasicQuest's script functions); true when it succeeded.
    bool DoString(const char* pszText);
    // sub_9765D0 (__cdecl, only for the event scripts' state 0xD67548; chunk 60): a new Lua
    // state (luaL_newstate inlined: lua_newstate, the panic function sub_9C2680) goes into
    // m_pState only (m_pMainState stays); without it 0. Else the base (with "coroutine"),
    // string and table libraries are opened into it (luaopen_base / luaopen_table inlined) and
    // 1 is returned.
    BOOL OpenLibState();
    // sub_9769D0 (__cdecl, only for the event scripts' state 0xD67548; chunk 60): the string on
    // the top of the main state's stack (luaL_checklstring(L, -1, NULL) inlined: a number is
    // converted in place, anything else raises the Lua error "string expected").
    const char* CheckTopString();

    lua_State*  m_pMainState;   // +00
    lua_State*  m_pState;       // +04
};

C_ASSERT(sizeof(CScriptState) == 8);

// 0xD67548: the event scripts' state (zero-filled, no initializer or destructor in the original).
extern CScriptState g_EventScriptState;

// 0xD23718: the quest scripts' state (zero-filled, no initializer or destructor in the
// original; QuestManager / QuestScriptLua).
extern CScriptState g_QuestScriptState;

// sub_976670: the script file of a path: <drive><dir><name>.LUA when it exists, else
// <drive><dir><name>.sct.
std::string ScriptState_ResolveFileName(const char* pszFullPath);
