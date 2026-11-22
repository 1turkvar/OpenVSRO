#include "SR_GameServer/QuestScriptLua.h"

#include <stdio.h>
#include <stdlib.h>

#include "SR_GameServer/GObj.h"
#include "SR_GameServer/Quest/NormalEvent.h"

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

