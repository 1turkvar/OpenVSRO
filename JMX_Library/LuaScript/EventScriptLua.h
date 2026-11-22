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

// Provided by chunk 74: the other script functions of the table (named by their script names;
// sub_930D90 is registered as LuabChkHiSilkEvent, LuaChkCurTimeEventItem and LuabEnableTalkMenu).
int SetEventOne(lua_State* L);  // 0x930A30
int SetEventTwo(lua_State* L);  // 0x930B70
int InsertPayItemCodeName(lua_State* L);  // 0x930BE0
int InsertPayItemRatio(lua_State* L);  // 0x930CD0
int InsertMenuStringList(lua_State* L);  // 0x930E60
int LuaInquirSameItem(lua_State* L);  // 0x931070
int LuaShowMenu(lua_State* L);  // 0x931180
int LuaSetCurPage(lua_State* L);  // 0x9318A0
int LuaFindEmptySlotNum(lua_State* L);  // 0x9318F0
int LuaAddItem_EXT(lua_State* L);  // 0x931970
int LuaDelItem_EXT(lua_State* L);  // 0x931D20
int LuaGetEventID(lua_State* L);  // 0x931B70
int LuaGetDropItemCount(lua_State* L);  // 0x931BB0
int LuaRanged_rand_f(lua_State* L);  // 0x931C00
int LuaGetPayItemRatio(lua_State* L);  // 0x931CA0
int LuaGetPayItemCount(lua_State* L);  // 0x931CF0
int LuaNpcHandlerNum(lua_State* L);  // 0x930E30
int LuaSpawnObject(lua_State* L);  // 0x932A20
int LuaRangedRand(lua_State* L);  // 0x931E60
int LuaRangedRandMinMax(lua_State* L);  // 0x931EA0
int LuaSetEventMultiNpc(lua_State* L);  // 0x9321A0
int LuaNpcMethodCanAchieveEvent(lua_State* L);  // 0x931F30
int LuaCompareGold(lua_State* L);  // 0x932520
int LuaOffGold(lua_State* L);  // 0x932580
int LuaInsertNpc(lua_State* L);  // 0x930C50
int LuaInsertDropItem(lua_State* L);  // 0x932110
int LuaGetPlayerLevel(lua_State* L);  // 0x931130
int LuaGetCurPage(lua_State* L);  // 0x930D50
int LuaOtherEventFlag(lua_State* L);  // 0x932260
int LuaInsertEvent(lua_State* L);  // 0x9322F0
int LuaInsertFunctionStringList(lua_State* L);  // 0x932640
int LuabChkHiSilkEvent(lua_State* L);  // 0x930D90
int LuaGetCountEmptyInventory(lua_State* L);  // 0x932490
int LuaGetEventMenuResponse(lua_State* L);  // 0x931830
int LuaGetItemSize(lua_State* L);  // 0x931870
int LuaSetNpcTalkMenu(lua_State* L);  // 0x9327D0
int LuaDeleteNpc(lua_State* L);  // 0x9329A0
int LuaSetEventTimer(lua_State* L);  // 0x9328C0
int LuaDisPlayEnableTalkMenuItem(lua_State* L);  // 0x930DC0
int LuaGiveEventPoint_EXP_Gold(lua_State* L);  // 0x932EF0
int LuaEventInQuireSameItem(lua_State* L);  // 0x933010
int LuaShowEventRewardWindow(lua_State* L);  // 0x9314E0
int LuabSetPayEvent(lua_State* L);  // 0x9315F0
int LuaEngageBuffSkill(lua_State* L);  // 0x9316E0
int LuaIsActiveBuff(lua_State* L);  // 0x931730
int LuaRanged_rand_n(lua_State* L);  // 0x931790
int LuaShowMenuCommon(lua_State* L);  // 0x931300
int LuaGetPlayerGender(lua_State* L);  // 0x931490

// sub_933210 (__cdecl; the event script host sub_9307A0): the 55 script functions registered
// into the event script state 0xD67548 in the original's order. Returns the last Register
// result (1).
bool EventScript_RegisterFunctions();
