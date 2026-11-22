#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>
#include <vector>

#include "SR_GameServer/Quest/QuestBase.h"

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
    // 27 (vf27 0x92E9A0; folded with 0x926B20, ported with that function): the drop item code
    // name is checked.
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
    BYTE            m_ab854[0x24];          // +854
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

// 0xD6D580: the 1 KB text of RaiseEvent's "UNHANDLED QUEST EVENT" message.
extern char g_szQuestDebugText[0x400];

// sub_930750 (reference data in eax, event ID pushed): the reward items of the event (the map
// +0xB58 of the reference data), NULL without them.
std::map<DWORD, RefEventRewardItemsRow*>* GameRefData_FindEventRewardItems(
    CGameReferenceData* pRef, DWORD dwEventID);
