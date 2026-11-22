#pragma once

#include <winsock2.h>
#include <windows.h>
#include <set>
#include <string>

// BasicQuest.h: leaf helpers of the quest objects of the quest scripts (CBasicQuest, vftable
// CQuestAType 0xB2A914, 103 slots; the quests of the vector 0xD67510). Their callers are the
// script bindings of sub_8706B0 (LuaSetStartCodition, LuaSetMissionData, ...). The class comes
// with a later chunk; the helpers reach its members and slots by offset until then.

class CBasicQuest;

// The 4-byte value +0x570 (WORD value, WORD set flag).
struct BASIC_QUEST_570
{
    WORD    wValue;         // +0
    WORD    wSet;           // +2
};

// Obj::SetField_0x56C (quest in eax, value pushed; sub_86A710): BYTE +0x56C. Returns the quest.
CBasicQuest* BasicQuest_Set56C(CBasicQuest* pQuest, BYTE byValue);
// Obj::SetField_0x484 (quest in eax, value in ecx; sub_86A600): DWORD +0x484. Returns the quest.
CBasicQuest* BasicQuest_Set484(CBasicQuest* pQuest, DWORD dwValue);
// Obj::GetField_0x48C (quest in eax; sub_86FEB0): DWORD +0x48C.
DWORD BasicQuest_Get48C(CBasicQuest* pQuest);
// sub_9286E0 (value in edi, quest in esi; sub_8703A0): slot 57 with the value, then the pair
// (BYTE +0x495, value) is inserted into the std::map<BYTE, DWORD> +0x3FC (an existing key keeps
// its value). eax is the address of a local pair (not usable).
void BasicQuest_Sub9286E0(DWORD dwValue, CBasicQuest* pQuest);
// sub_928720 (quest in ecx, value in edx; sub_86D2E0): slot 93 (value, 1); its result.
int BasicQuest_CallSlot93(CBasicQuest* pQuest, DWORD dwValue);
// sub_928730 (out in eax, quest in ecx; sub_86D3A0, sub_86F9B0, sub_86FAB0): a copy of +0x570.
// Returns pOut.
BASIC_QUEST_570* BasicQuest_Get570(BASIC_QUEST_570* pOut, CBasicQuest* pQuest);
// sub_928740 (quest in eax, value in cx; sub_86A710): +0x570 = value, +0x572 = 1. Returns the
// quest.
CBasicQuest* BasicQuest_Set570(CBasicQuest* pQuest, WORD wValue);
// sub_928760 (quest in ecx, first in edx, second pushed; sub_86DEB0, sub_86E120): slot 70
// (second, first); its result.
int BasicQuest_CallSlot70(CBasicQuest* pQuest, DWORD dwFirst, DWORD dwSecond);
// sub_928780 (quest in ecx, value in edx; sub_86E060): slot 59 (value); its result.
int BasicQuest_CallSlot59(CBasicQuest* pQuest, DWORD dwValue);
// sub_928790 (quest in ecx, value in edx; sub_86E120): slot 63 (value, 0); its result.
int BasicQuest_CallSlot63(CBasicQuest* pQuest, DWORD dwValue);
// Obj::GetField_0x308 / Obj::GetField_0x300 (quest in eax; sub_86E120): DWORD +0x308 / +0x300.
DWORD BasicQuest_Get308(CBasicQuest* pQuest);
DWORD BasicQuest_Get300(CBasicQuest* pQuest);

// ---------------------------------------------------------------------------------------------
// The data the quest scripts build for their quests.

// The reward item the scripts put into the item map of the quest (0x28 bytes; filled from a
// RefQuestRewardItemsRow: ItemObjID, dw2C, 1, str30).
struct sQuestRewardItem
{
    // sub_871BF0 (__stdcall): the string is constructed, then the DWORDs zeroed and the string
    // cleared.
    sQuestRewardItem();

    DWORD       m_dwItemObjID;      // +00
    DWORD       m_dw04;             // +04
    DWORD       m_dw08;             // +08 1 when filled
    std::string m_strRentCodeName;  // +0C
};

C_ASSERT(sizeof(sQuestRewardItem) == 0x28);

// The reward item of a reward group (0x44 bytes; filled from a RefQuestRewardItemsRow: str0C,
// dw28, dw2C, ItemObjID, str30).
struct sQuestRewardGroupItem
{
    // sub_871C60 (__stdcall): both strings constructed and cleared, then the DWORDs zeroed.
    sQuestRewardGroupItem();

    std::string m_str00;            // +00
    DWORD       m_dw1C;             // +1C
    DWORD       m_dw20;             // +20
    DWORD       m_dwItemObjID;      // +24
    std::string m_strRentCodeName;  // +28
};

C_ASSERT(sizeof(sQuestRewardGroupItem) == 0x44);

// A named parameter of a quest ("MATTR_LUCK", "MATTR_ATHANASIA", ...; 0x24 bytes). The copy
// constructor (sub_91B2B0: the string, then +1C and +20) is the compiler's.
struct sQuestParam
{
    // sub_91B8A0 (__stdcall)
    sQuestParam()
        : m_dwValue(0), m_dw20(0)
    {
    }

    std::string m_strName;          // +00
    DWORD       m_dwValue;          // +1C
    DWORD       m_dw20;             // +20
};

C_ASSERT(sizeof(sQuestParam) == 0x24);

#pragma pack(push, 1)

// The head of the mission objects of a quest (the vector +0x3EC of the quest, filled by
// sub_929660 by mission kind; packed). +00 the quest, +04 the owner, +08 the mission index.
struct sQuestMissionHead
{
    sQuestMissionHead()
        : m_dw04(0), m_by08(0), m_dw11(1)
    {
    }

    DWORD       m_dwQuest;          // +00 not set by the constructors
    DWORD       m_dw04;             // +04
    BYTE        m_by08;             // +08
    DWORD       m_dw09;             // +09
    DWORD       m_dw0D;             // +0D
    DWORD       m_dw11;             // +11 1
};

C_ASSERT(sizeof(sQuestMissionHead) == 0x15);

// The mission object of kind 12 (0x3A bytes, packed).
struct sQuestMission12 : public sQuestMissionHead
{
    // sub_91B9E0 (object in edi): the head, the set, then the members in the order below.
    sQuestMission12();

    DWORD       m_dw15;             // +15
    BYTE        m_by19;             // +19
    BYTE        m_by1A;             // +1A
    BYTE        m_by1B;             // +1B 3
    BYTE        m_by1C;             // +1C 3
    BYTE        m_byCount;          // +1D the BYTEs used of +1E
    BYTE        m_ab1E[6];          // +1E
    BYTE        m_by24;             // +24 2
    std::set<WORD> m_setWord;       // +25
    DWORD       m_dw31;             // +31
    BYTE        m_by35;             // +35
    DWORD       m_dw36;             // +36 1
};

C_ASSERT(FIELD_OFFSET(sQuestMission12, m_setWord) == 0x25);
C_ASSERT(sizeof(sQuestMission12) == 0x3A);

#pragma pack(pop)

// A world ID and layer pair, both 1 when constructed.
struct sQuestWorldLayer
{
    // Inlined in the dynamic initializer sub_AD0840.
    sQuestWorldLayer() : wWorldID(1), wLayer(1) {}

    WORD        wWorldID;           // +00
    WORD        wLayer;             // +02
};

C_ASSERT(sizeof(sQuestWorldLayer) == 4);

// 0xD24594: the three world / layer pairs of the quest QNO_TQ_BAEKRYOUNG_17 (CQNO_TQ_BAEKRYOUNG_17
// ::vf103 puts entry 0 into its GAMEWORLD_CREATE_REQUEST; OnUpdate / OnLeaveWorld search the
// world IDs up to 0xD245A0). Dynamic initializer sub_AD0840 (all six WORDs 1, eax 1).
const int BAEKRYOUNG17_WORLD_LAYER_COUNT = 3;
extern sQuestWorldLayer g_aBaekryoung17WorldLayer[BAEKRYOUNG17_WORLD_LAYER_COUNT];
