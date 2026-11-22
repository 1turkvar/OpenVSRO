#pragma once

#include <winsock2.h>
#include <windows.h>

// EventScriptLua.h: the script functions the event scripts call (registered by sub_933210 into
// the event script state 0xD67548 under their script names) and their helpers. They work on the
// event script data g_pEventScriptData (QuestScriptData.h). The other functions of the table
// come with chunk 74.

struct lua_State;
class CQuestScriptData;

// "LuaTerminateMenu" (sub_931BE0): the player's slot 85 (TerminateMenu). 0 (no results).
int LuaTerminateMenu(lua_State* L);
// "LuaDeleteObject" (sub_9322A0): the object of the event dies (SetLifeState 3, 255, 0.0) and
// drops its event handlers (slot 79 with 0). 0 (no results).
int LuaDeleteObject(lua_State* L);
// "LuaNpcSpownCount" (sub_9322E0): the NPC spawn count of the event script data goes up. 0.
int LuaNpcSpownCount(lua_State* L);

// sub_9330D0 (__cdecl; sub_916430, sub_916710): the counts of both name lists of the event
// script data zero. Returns the data.
CQuestScriptData* EventScriptData_ResetListCounts();

// sub_9330F0 (position in esi; LuaSpawnObject sub_932A20): the position moved by a random
// distance in a random direction (x / z) and normalized into its region. Nothing happens for a
// range up to 0.000001. The range is at least 1.0; the distance is 0 .. a third of it on top of
// a base of two thirds (rand() % 101 below 70), one third (below 90) or nothing, and at least
// fMinDist.
void EventScript_RandomizeSpawnPos(float* pPos, float fRange, WORD* pRegion, float fMinDist);
