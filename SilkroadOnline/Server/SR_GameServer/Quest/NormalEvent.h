#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>
#include <vector>

#include "SR_GameServer/Quest/QuestBase.h"
#include "SR_GameServer/GObjPC.h"

class CGObjChar;

class CGameReferenceData;

class IGObj;

struct RefEventRewardItemsRow;

namespace Quest { class CGameServer; }

// NormalEvent.h: CNormalEvent (vftable 0xB3F29C, 46 slots, 0x8E4 bytes), the event object of the
// event scripts (base of CEventAType and the CQEV_* events; static objects such as 0xD23CB0).
// Its script (chunk 74) fills the pay items, the drop items, the NPCs and the reward; the event
// raises of the quest manager reach the handler slots 36 .. 45 through RaiseEvent.

// The reward item of an event (0x2C bytes, new'd by LoadReward from the _RefEventRewardItems row
// of the item).
struct sEventRewardItem
{
    // sub_92DB00 (__stdcall): the string, the float, the DWORDs, then the string cleared.
    sEventRewardItem();
    // The destructor (sub_92DD60, the string only; eax 0) is the compiler's.

    DWORD       m_dwRefItemID;      // +00 ItemObjID
    DWORD       m_dwCount;          // +04 the row's dw08
    DWORD       m_bSelected;        // +08 chosen for the player (PickRandomReward / event 60)
    float       m_fRatio;           // +0C the row's f0C, percent
    std::string m_strRentCodeName;  // +10
};

C_ASSERT(FIELD_OFFSET(sEventRewardItem, m_strRentCodeName) == 0x10);

C_ASSERT(sizeof(sEventRewardItem) == 0x2C);

// The reward of an event (0x20 bytes at +0x4C0, from the _RefEventReward row of the event).
struct sEventReward
{
    typedef std::map<DWORD, sEventRewardItem*> ItemMap;

    // sub_92DB70 (__stdcall): the map, then Clear.
    sEventReward();
    // sub_92DBD0 (__stdcall): the items freed, the map emptied (see the bug there).
    ~sEventReward();
    // sub_92DCC0 (object in eax): the values zero, the map emptied (without freeing the items).
    // eax is the map's head node; no caller reads it.
    void Clear();

    int         m_nGold;            // +00 dw08
    int         m_nExp;             // +04 dw0C
    int         m_nSPExp;           // +08 dw10
    int         m_nSkillPoint;      // +0C dw14
    BYTE        m_byHwanLevel;      // +10 b18
    BYTE        m_byInventoryExpand;// +11 b19
    BYTE        m_byItemCount;      // +12 b05
    BYTE        m_byType;           // +13 b04: 0 every item, 1 the player's choice (event 60),
                                    //          2 one random item
    ItemMap     m_mapItem;          // +14 by ItemObjID
};

C_ASSERT(FIELD_OFFSET(sEventReward, m_byType) == 0x13);

C_ASSERT(FIELD_OFFSET(sEventReward, m_mapItem) == 0x14);

C_ASSERT(sizeof(sEventReward) == 0x20);

// The 4-byte member +0x30 of an event (twin of the quest manager's CQuestScriptHost). Its
// constructor only touches globals; the original never writes the member itself.
struct CEventScriptHost
{
    // sub_9307A0 (object pushed, ret 4; eax = the object): the event script state opened, the
    // script functions registered (sub_933210), then the event script data 0xC82780 set to 0 and
    // made again (operator new 0x3804, CQuestScriptData ctor; NULL when new fails).
    // BUG(GS-2030): every event constructor makes a new data object; the previous one leaks.
    CEventScriptHost();

    DWORD   m_dw00;
};

C_ASSERT(sizeof(CEventScriptHost) == 4);

class CNormalEvent : public CQuestBase
{
public:
    // CNormalEvent::ctor (0x92DDD0, chunk 98).
    explicit CNormalEvent(const char* pszCodeName);
    // CNormalEvent::dtor (0x92DF00, chunk 98; its body starts with g_EventScriptState.Close(),
    // 0x976640); slot 20 is the scalar deleting destructor
    // (CNormalEvent::vf20 0x92DEE0).
    virtual ~CNormalEvent();                                                // 20

    // 2 (vf02 0x92E800)
    virtual int RaiseEvent(DWORD dwArg1, DWORD dwEvent, DWORD dwKind, DWORD dwPlayer);
    // 3 (vf03 0x92F460)
    virtual int OnAccepted(CGObjPC* pPC);
    // 4 (vf04 0x92E700)
    virtual int Slot04();
    // 16 (vf16 0x92E970): the first handler of the NPC dwObj (its index in m_vecNPC).
    // Returns the index * 32.
    virtual int Slot16(DWORD dwValue, DWORD dwObj);
    // 17 (vf17 0x92E380)
    virtual int Slot17();
    // 18 (vf18 0x92E540, chunk 74)
    virtual int Slot18(const char* pszArg);

    // 21: pure here; the set-up of the derived event (CEventAType: return 1).
    virtual int SetupConfig() = 0;                                          // 21
    // 22 (0x529760, mov eax, 1 / ret 0xC), 23 (0x677A00, ret 4), 24 (0x9856E0, ret 8).
    virtual int Slot22(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3)
    {
        return 1;
    }
    virtual int Slot23(DWORD dwArg1)
    {
        return 1;
    }
    virtual int Slot24(DWORD dwArg1, DWORD dwArg2)
    {
        return 1;
    }
    // 25 (vf25 0x92F130)
    virtual int GiveEventItems(IGObj* pObj);
    // 26 (vf26 0x92EE90)
    virtual int GiveReward(IGObj* pObj, IGObj* pSource);
    // 27 (vf27 0x92E9A0; the code of 0x926B20, CQuestBase::RegisterAtRefObj): the event is
    // registered at the reference object of the drop item code name.
    virtual int CheckItemCodeName(const char* pszCodeName);
    // 28 (vf28 0x92F740)
    virtual int SetupNPCs();
    // 29 (nullsub_6 0x92F270, ret 0x10): eax is not set; 0 here.
    virtual int OnEvent29(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
    {
        return 0;
    }
    // 30 (vf30 0x92EB60, chunk 74)
    virtual int OnEvent30(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer);
    // 31 (vf31 0x92F880)
    virtual int LoadReward(DWORD dwEventID);
    // 32 (vf32 0x92FB20)
    virtual int PickRandomReward();
    // 33 (vf33 0x92FBE0)
    virtual int HasRewardSlots(IGObj* pObj);
    // 34 (sub_929540, chunk 97; folded with CBasicQuest slot 100, does not use the object): the
    // items of the code name taken from the player.
    virtual int TakeItems(IGObj* pObj, const char* pszCodeName, int nCount);
    // 35 (vf35 0x92FCB0)
    virtual int ClearRewardSelection();
    // 36 .. 45: the handlers of the events 1, 4, 6, 9, 11, 15, 21, 20, 28 and 60 (RaiseEvent's
    // arguments). The ones without a body here are nullsub_6 (eax not set; 0 here).
    virtual int OnEvent01(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer);  // 36 vf36
    virtual int OnEvent04(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer);  // 37 vf37
    virtual int OnEvent06(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer);  // 38 vf38
    virtual int OnEvent09(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)   // 39
    {
        return 0;
    }
    virtual int OnEvent11(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer);  // 40 vf40
    virtual int OnEvent15(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)   // 41
    {
        return 0;
    }
    virtual int OnEvent21(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)   // 42
    {
        return 0;
    }
    virtual int OnEvent20(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)   // 43
    {
        return 0;
    }
    virtual int OnEvent28(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)   // 44
    {
        return 0;
    }
    virtual int OnEvent60(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer);  // 45 vf45

    // sub_92E360 (index in eax, event in ecx): the first handler of the NPC of the index.
    DWORD GetNPCHandler(int nIndex)
    {
        return m_aadwNPCHandler[nIndex][0];
    }
    // sub_92E370 (event in eax, index in edx, value in ecx): DWORD nIndex of the handler table
    // (4-byte steps, unlike GetNPCHandler). Returns the event.
    CNormalEvent* SetHandlerValue(int nIndex, DWORD dwValue)
    {
        (&m_aadwNPCHandler[0][0])[nIndex] = dwValue;
        return this;
    }
    // sub_92F720 (event in eax, index in ecx): +0x878 DWORD of the index.
    DWORD GetValue878(int nIndex)
    {
        return m_adw878[nIndex];
    }
    // sub_92F730 (event in eax, index in ecx): the pay item code name of the index.
    const char* GetPayItem(int nIndex)
    {
        return m_apszPayItem[nIndex];
    }
    // sub_92F6D0 (event in edx, NPC in ebx): the index of the NPC in m_vecNPC, its size when it
    // is not there.
    int FindNPCIndex(DWORD dwNPC);
    // sub_92F500 (event in edx): the cumulative ratios of the pay items. Returns the address of
    // the last one written.
    float* BuildCumulativeRatios();
    // sub_92F540 (event in edi, player in ebx): a random pay item index by the event's rule.
    int PickPayItemIndex(IGObj* pPlayer);
    // sub_92FD10 (event in ecx, source in edx, player pushed): GiveReward == 1.
    BOOL GiveRewardOk(IGObj* pSource, IGObj* pObj);

    CEventScriptHost m_ScriptHost;          // +030
    BYTE            m_ab034[0x194];         // +034
    const char*     m_pszFunction;          // +1C8 the script function of event 11
    BYTE            m_ab1CC[0x20];          // +1CC
    int             m_nNpcMode;             // +1EC
    DWORD           m_dwTalkMenuItem;       // +1F0
    const char*     m_pszNPCCodeName;       // +1F4
    BYTE            m_ab1F8[0x24];          // +1F8
    DWORD           m_aadwNPCHandler[5][8]; // +21C per NPC: the handlers of the events 1, 11
                                            //       and 60, then free DWORDs
    const char*     m_pszTalk;              // +2BC "SN_TALK_COMMON_OK"
    int             m_nPayItemCount;        // +2C0
    std::vector<int> m_vecPayItemCount;     // +2C4 -1: an item without a count
    int             m_nRatioCount;          // +2D4
    DWORD           m_dw2D8;                // +2D8
    int             m_nDropItemCount;       // +2DC 1
    float           m_afCumRatio[100];      // +2E0
    float           m_afDropRatio[20];      // +470
    sEventReward    m_Reward;               // +4C0
    float           m_afRatio[100];         // +4E0
    const char*     m_apszPayItem[100];     // +670
    const char*     m_apszDropItem[20];     // +800
    DWORD           m_dwTalkMenuTitle;      // +850
    const char*     m_psz854;               // +854 a talk text of the event (SetupConfig)
    const char*     m_psz858;               // +858 a talk text of the event (SetupConfig)
    BYTE            m_ab85C[0x1C];          // +85C
    DWORD           m_adw878[20];           // +878
    std::vector<CGObjChar*> m_vecNPC;       // +8C8
    int             m_nEvent01Mode;         // +8D8 1: event 1 goes to slot 29, else slot 30
    DWORD           m_dw8DC;                // +8DC
    WORD            m_w8E0;                 // +8E0 1
    WORD            m_w8E2;                 // +8E2 1
};

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_pszFunction) == 0x1C8);

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_nNpcMode) == 0x1EC);

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_pszNPCCodeName) == 0x1F4);

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_aadwNPCHandler) == 0x21C);

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_pszTalk) == 0x2BC);

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_vecPayItemCount) == 0x2C4);

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_nDropItemCount) == 0x2DC);

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_afDropRatio) == 0x470);

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_Reward) == 0x4C0);

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_afRatio) == 0x4E0);

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_apszPayItem) == 0x670);

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_apszDropItem) == 0x800);

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_adw878) == 0x878);

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_vecNPC) == 0x8C8);

C_ASSERT(FIELD_OFFSET(CNormalEvent, m_nEvent01Mode) == 0x8D8);

C_ASSERT(sizeof(CNormalEvent) == 0x8E4);

// 0xC8277C: the quest game server the event scripts use (a copy of g_pQuestGameServer, set by
// sub_915470).
extern Quest::CGameServer* g_pEventGameServer;

// sub_930820 (__cdecl; chunk 60): every "./Script/VIETNAM/*.sct" file is run in the event
// scripts' state 0xD67548 (CScriptState::DoFile); a file that fails asserts and returns 0. 1
// otherwise. The same code as QuestScript_LoadFiles (sub_869B60).
int EventScript_LoadFiles();

// 0xD6D580: the 1 KB text of RaiseEvent's "UNHANDLED QUEST EVENT" message.
extern char g_szQuestDebugText[0x400];

// sub_930750 (reference data in eax, event ID pushed): the reward items of the event (the map
// +0xB58 of the reference data), NULL without them.
std::map<DWORD, RefEventRewardItemsRow*>* GameRefData_FindEventRewardItems(
    CGameReferenceData* pRef, DWORD dwEventID);


class IGObj;

// QuestScriptData.h: CQuestScriptData (0x3804 bytes), the data the script functions of the quest
// and event scripts fill and read while a script runs. Two objects exist: 0xC826F4 for the quest
// scripts (made by the quest manager's script host, sub_869AE0) and 0xC82780 for the event
// scripts (made again by every CNormalEvent constructor, sub_9307A0). Members nobody reads yet
// keep neutral names; their users come with chunks 42 / 74.

// A list of names of the script data (0x28 bytes). The two lists are separate types in the
// binary (one compiler constructor / destructor each: sub_92D170 / sub_92D1D0 for +0x3788 and
// sub_92D270 / sub_92D2D0 for +0x37B0); the constructor zeroes the vectors only.
template <int TAG>
struct sQuestScriptListT
{
    DWORD                       m_dw00;     // +00 not set by the constructor
    int                         m_nCount;   // +04 the names the script listed
    std::vector<std::string>    m_vecName;  // +08
    std::vector<std::string>    m_vec18;    // +18
};

typedef sQuestScriptListT<0> sQuestScriptListA;   // +0x3788

typedef sQuestScriptListT<1> sQuestScriptListB;   // +0x37B0 the quest list ("QUEST_LIST()")

C_ASSERT(FIELD_OFFSET(sQuestScriptListA, m_vecName) == 0x08);

C_ASSERT(sizeof(sQuestScriptListA) == 0x28);

// The block +0x7A8 of the script data (0x2FE0 bytes). Its constructor (sub_92CEC0) and destructor
// (sub_92CFA0) are the compiler's: the string, the five vectors and the map.
struct sQuestScriptBlock
{
    DWORD                       m_adwNPCHandler[8]; // +0000 the quest's NPC handlers (C63x)
    BYTE                        m_ab20[0x30];       // +0020
    std::string                 m_str50;            // +0050
    DWORD                       m_dwQuestID;        // +006C the quest the script runs for
    BYTE                        m_ab70[0x30];       // +0070
    DWORD                       m_dwFlags;          // +00A0 the flags of the quest being set up
    BYTE                        m_abA4[0x2C];       // +00A4
    int                         m_nNPCHandlerCount; // +00D0 the entries of m_adwNPCHandler
    BYTE                        m_abD4[0x2EA0];     // +00D4
    std::vector<std::string>    m_vec2F74;          // +2F74
    std::vector<std::string>    m_vec2F84;          // +2F84
    std::vector<std::string>    m_vec2F94;          // +2F94
    std::vector<std::string>    m_vec2FA4;          // +2FA4
    std::vector<std::string>    m_vec2FB4;          // +2FB4
    std::map<DWORD, DWORD>      m_map2FC4;          // +2FC4 4-byte key and value (sub_92D3C0)
    IGObj*                      m_pPlayer;          // +2FD0 the player the quest script runs for
    IGObj*                      m_pObject;          // +2FD4 the other object of the event (C63x)
    int                         m_nKind;            // +2FD8 the kind of the event
    BYTE                        m_ab2FDC[0x04];     // +2FDC
};

C_ASSERT(FIELD_OFFSET(sQuestScriptBlock, m_str50) == 0x50);

C_ASSERT(FIELD_OFFSET(sQuestScriptBlock, m_dwFlags) == 0xA0);

C_ASSERT(FIELD_OFFSET(sQuestScriptBlock, m_nNPCHandlerCount) == 0xD0);

C_ASSERT(FIELD_OFFSET(sQuestScriptBlock, m_vec2F74) == 0x2F74);

C_ASSERT(FIELD_OFFSET(sQuestScriptBlock, m_map2FC4) == 0x2FC4);

C_ASSERT(FIELD_OFFSET(sQuestScriptBlock, m_pPlayer) == 0x2FD0);

C_ASSERT(sizeof(sQuestScriptBlock) == 0x2FE0);

class CQuestScriptData
{
public:
    // sub_92CD90 (__stdcall)
    CQuestScriptData();

    GAMEWORLD_CREATE_REQUEST    m_WorldReq;         // +0000
    BYTE                        m_ab030[0x740];     // +0030
    IGObj*                      m_pPlayer;          // +0770 the player of the event script
    IGObj*                      m_pObject;          // +0774 the object of the event (NPC)
    BYTE                        m_ab778[0x08];      // +0778
    DWORD                       m_dw780;            // +0780
    DWORD                       m_dw784;            // +0784
    WORD                        m_w788;             // +0788
    WORD                        m_w78A;             // +078A
    Vector3                     m_vPos;             // +078C
    BYTE                        m_ab798[0x0C];      // +0798
    int                         m_nNpcSpawnCount;   // +07A4 "LuaNpcSpownCount"
    sQuestScriptBlock           m_Block;            // +07A8
    sQuestScriptListA           m_ListA;            // +3788
    sQuestScriptListB           m_ListB;            // +37B0
    std::string                 m_strKind;          // +37D8 "Event"
    std::vector<DWORD>          m_vec37F4;          // +37F4 element type not known yet
};

C_ASSERT(FIELD_OFFSET(CQuestScriptData, m_pPlayer) == 0x770);

C_ASSERT(FIELD_OFFSET(CQuestScriptData, m_dw780) == 0x780);

C_ASSERT(FIELD_OFFSET(CQuestScriptData, m_vPos) == 0x78C);

C_ASSERT(FIELD_OFFSET(CQuestScriptData, m_nNpcSpawnCount) == 0x7A4);

C_ASSERT(FIELD_OFFSET(CQuestScriptData, m_Block) == 0x7A8);

C_ASSERT(FIELD_OFFSET(CQuestScriptData, m_ListA) == 0x3788);

C_ASSERT(FIELD_OFFSET(CQuestScriptData, m_ListB) == 0x37B0);

C_ASSERT(FIELD_OFFSET(CQuestScriptData, m_strKind) == 0x37D8);

C_ASSERT(sizeof(CQuestScriptData) == 0x3804);

// 0xC826F4: the quest scripts' data. 0xC82780: the event scripts' data.
extern CQuestScriptData* g_pQuestScriptData;

extern CQuestScriptData* g_pEventScriptData;

// ---------------------------------------------------------------------------------------------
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
void EventScript_RandomizeSpawnPos(Vector3* pPos, float fRange, WORD* pRegion, float fMinDist);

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
