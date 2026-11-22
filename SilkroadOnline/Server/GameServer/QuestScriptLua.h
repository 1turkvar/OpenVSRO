#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

// QuestScriptLua.h: the script functions the quest scripts call (registered by sub_8706B0 into
// the script state 0xD23718 under their script names) and the file helper of the script state
// (part 203). The script functions work on the quest script data 0xC826F4 (sub_92CD90,
// 0x3804 bytes), whose members are reached by offset until the class is ported.

struct lua_State;
class CQuestScriptData;
class IGObj;

// 0xC826F4: the quest script data.
extern CQuestScriptData* g_pQuestScriptData;

// The members of the quest script data the functions here use.
// +0x848: the flags of the quest being set up (sub_870590 clears them).
inline DWORD& QuestScriptData_Flags()
{
    return *(DWORD*)((BYTE*)g_pQuestScriptData + 0x848);
}

// +0x3778: the player the script runs for.
inline IGObj* QuestScriptData_Player()
{
    return *(IGObj**)((BYTE*)g_pQuestScriptData + 0x3778);
}

// "LuaSetRealTime" (sub_86BA00): flag 0x100000 of the quest. 0 (no results).
int LuaSetRealTime(lua_State* L);
// "LuaTerminateQuestMenu" (sub_86CCB0): the player's slot 85 (TerminateMenu). 0 (no results).
int LuaTerminateQuestMenu(lua_State* L);

// sub_976670 (result in esi, path pushed; the script state's file loader sub_976A30): the
// drive, directory and file name of the path with ".LUA"; when that file cannot be opened for
// reading, the same with ".sct" (returned whether it opens or not). The extension of the path
// is dropped.
std::string ScriptState_ResolveFileName(const char* pszFullPath);
