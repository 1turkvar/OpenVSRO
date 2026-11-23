#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "SR_GameServer/Quest/QuestBase.h"

// BasicQuest.h: leaf helpers of the quest objects of the quest scripts (CBasicQuest, vftable
// CQuestAType 0xB2A914, 103 slots; the quests of the vector 0xD67510). Their callers are the
// script bindings of sub_8706B0 (LuaSetStartCodition, LuaSetMissionData, ...). The class comes
// with a later chunk; the helpers reach its members and slots by offset until then.

// The 4-byte value +0x570 (WORD value, WORD set flag).
struct BASIC_QUEST_570
{
    WORD    wValue;         // +0
    WORD    wSet;           // +2
};

// CBasicQuest (vftable 0xB3EC04, 103 slots; ctor 0x91E200, chunk 87): the quest object of the
// quest scripts. The full layout comes with a later chunk; declared here are the base and the
// fields its leaf functions use. The slots 57 .. 93 called below are not declared yet: the
// calls go through the vftable by index (GetSlot), as the binary does.
class CBasicQuest : public CQuestBase
{
public:
    // CBasicQuest::ctor (0x91E200, chunk 87; the code name in edx, the object pushed).
    explicit CBasicQuest(const char* pszCodeName);

    // Obj::SetField_0x56C (quest in eax, value pushed; sub_86A710): BYTE +0x56C. Returns the quest.
    CBasicQuest* Set56C(BYTE byValue);
    // Obj::SetField_0x484 (quest in eax, value in ecx; sub_86A600): DWORD +0x484. Returns the quest.
    CBasicQuest* Set484(DWORD dwValue);
    // Obj::GetField_0x48C (quest in eax; sub_86FEB0): DWORD +0x48C.
    DWORD Get48C() const;
    // sub_9286E0 (value in edi, quest in esi; sub_8703A0): slot 57 with the value, then the pair
    // (BYTE +0x495, value) is inserted into the std::map<BYTE, DWORD> +0x3FC (an existing key keeps
    // its value). eax is the address of a local pair (not usable).
    void Sub9286E0(DWORD dwValue);
    // sub_928720 (quest in ecx, value in edx; sub_86D2E0): slot 93 (value, 1); its result.
    int CallSlot93(DWORD dwValue);
    // sub_928730 (out in eax, quest in ecx; sub_86D3A0, sub_86F9B0, sub_86FAB0): a copy of +0x570.
    // Returns pOut.
    BASIC_QUEST_570* Get570(BASIC_QUEST_570* pOut);
    // sub_928740 (quest in eax, value in cx; sub_86A710): +0x570 = value, +0x572 = 1. Returns the
    // quest.
    CBasicQuest* Set570(WORD wValue);
    // sub_928760 (quest in ecx, first in edx, second pushed; sub_86DEB0, sub_86E120): slot 70
    // (second, first); its result.
    int CallSlot70(DWORD dwFirst, DWORD dwSecond);
    // sub_928780 (quest in ecx, value in edx; sub_86E060): slot 59 (value); its result.
    int CallSlot59(DWORD dwValue);
    // sub_928790 (quest in ecx, value in edx; sub_86E120): slot 63 (value, 0); its result.
    int CallSlot63(DWORD dwValue);
    // Obj::GetField_0x308 / Obj::GetField_0x300 (quest in eax; sub_86E120): DWORD +0x308 / +0x300.
    DWORD Get308() const;
    DWORD Get300() const;

private:
    typedef int (__thiscall* PFN_SLOT_1)(CBasicQuest*, DWORD);
    typedef int (__thiscall* PFN_SLOT_2)(CBasicQuest*, DWORD, DWORD);

    // The vftable entry nSlot (slots not declared in this class yet).
    void* GetSlot(int nSlot) const
    {
        return (*(void* const* const*)this)[nSlot];
    }

public:
    BYTE                    m_ab030[0x300 - 0x30];
    DWORD                   m_dw300;            // +300
    BYTE                    m_ab304[4];
    DWORD                   m_dw308;            // +308
    BYTE                    m_ab30C[0x3FC - 0x30C];
    std::map<BYTE, DWORD>   m_mapValue;         // +3FC keyed by the BYTE +0x495
    BYTE                    m_ab408[0x484 - 0x3FC - sizeof(std::map<BYTE, DWORD>)];
    DWORD                   m_dw484;            // +484
    BYTE                    m_ab488[4];
    DWORD                   m_dw48C;            // +48C
    BYTE                    m_ab490[5];
    BYTE                    m_by495;            // +495
    BYTE                    m_ab496[0x56C - 0x496];
    BYTE                    m_by56C;            // +56C
    BYTE                    m_ab56D[3];
    BASIC_QUEST_570         m_570;              // +570
};

C_ASSERT(FIELD_OFFSET(CBasicQuest, m_dw300) == 0x300);

C_ASSERT(FIELD_OFFSET(CBasicQuest, m_mapValue) == 0x3FC);

C_ASSERT(FIELD_OFFSET(CBasicQuest, m_dw484) == 0x484);

C_ASSERT(FIELD_OFFSET(CBasicQuest, m_by495) == 0x495);

C_ASSERT(FIELD_OFFSET(CBasicQuest, m_570) == 0x570);

// The quests with a C++ class of their own (QSP_*_EXINVENTORY_*, QNO_TQ_FINDTHIEF_*, ...; one
// .h / .cpp per quest under Quest\): a CBasicQuest built with the quest's code name; the
// class adds only its vftable (its own slots come with the quest's chunk).
#define BASIC_QUEST_CLASS(Class)                                                            \
    class Class : public CBasicQuest                                                        \
    {                                                                                       \
    public:                                                                                 \
        explicit Class(const char* pszCodeName)                                             \
            : CBasicQuest(pszCodeName)                                                      \
        {                                                                                   \
        }                                                                                   \
    };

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

// The mission objects built by the quest setups (chunks 81, 101, 104, 120, 121: operator new,
// the constructor, then the quest's values). The kind in the name is the one their callers
// store at +09. The constructors (record in eax) are defined in QEV_WINTER_EVENT_2009.cpp (the
// .obj range of their bodies); the members they leave alone are filled by the setups:
// +0D the contents string, +15 the NPC / monster code name.

// The mission object of kind 3 (0x121 bytes).
struct sQuestMission3 : public sQuestMissionHead
{
    // sub_872040: the head, then the members marked 0 / 1 below.
    sQuestMission3();

    DWORD       m_dw15;             // +015
    BYTE        m_by19;             // +019 0
    DWORD       m_adw1A[10];        // +01A 0
    DWORD       m_adw42[10];        // +042 item code names (not set)
    BYTE        m_by6A;             // +06A 0
    DWORD       m_adw6B[10];        // +06B 0
    DWORD       m_adw93[11];        // +093 not set
    BYTE        m_byBF;             // +0BF 0, the talk count
    DWORD       m_adwC0[19];        // +0C0 talk strings (not set)
    DWORD       m_dw10C;            // +10C 1
    BYTE        m_by110;            // +110 0
    DWORD       m_dw111;            // +111 1
    DWORD       m_dw115;            // +115 0
    DWORD       m_dw119;            // +119 0
    DWORD       m_dw11D;            // +11D 0
};

C_ASSERT(FIELD_OFFSET(sQuestMission3, m_adw42) == 0x42);
C_ASSERT(FIELD_OFFSET(sQuestMission3, m_adwC0) == 0xC0);
C_ASSERT(FIELD_OFFSET(sQuestMission3, m_dw10C) == 0x10C);
C_ASSERT(sizeof(sQuestMission3) == 0x121);

// The mission object of kind 4 (0x71 bytes).
struct sQuestMission4 : public sQuestMissionHead
{
    // sub_8720D0: the head, the eleven DWORDs +19 and +6D zero.
    sQuestMission4();

    DWORD       m_dw15;             // +15
    DWORD       m_adw19[11];        // +19 0
    DWORD       m_adw45[10];        // +45 item code names (not set)
    DWORD       m_dw6D;             // +6D 0
};

C_ASSERT(FIELD_OFFSET(sQuestMission4, m_adw45) == 0x45);
C_ASSERT(sizeof(sQuestMission4) == 0x71);

// The mission object of kind 6 (0xA7 bytes).
struct sQuestMission6 : public sQuestMissionHead
{
    // sub_872110: the head, then the members marked 0 / 1 below.
    sQuestMission6();

    DWORD       m_dw15;             // +15
    DWORD       m_dw19;             // +19 not set
    BYTE        m_by1D;             // +1D 0
    DWORD       m_adw1E[19];        // +1E talk strings (not set)
    BYTE        m_by6A;             // +6A 0
    DWORD       m_dw6B;             // +6B 1
    DWORD       m_adw6F[14];        // +6F 0
};

C_ASSERT(FIELD_OFFSET(sQuestMission6, m_by6A) == 0x6A);
C_ASSERT(sizeof(sQuestMission6) == 0xA7);

// The mission object of kind 8 (0x7E bytes): kind 4's members and four more.
struct sQuestMission8 : public sQuestMission4
{
    // sub_872170: kind 4's values (inlined), then the members below.
    sQuestMission8();

    DWORD       m_dw71;             // +71 1
    DWORD       m_dw75;             // +75 1
    BYTE        m_by79;             // +79 0
    DWORD       m_dw7A;             // +7A 0
};

C_ASSERT(FIELD_OFFSET(sQuestMission8, m_dw71) == 0x71);
C_ASSERT(sizeof(sQuestMission8) == 0x7E);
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

// ---------------------------------------------------------------------------------------------
// Chunk 59: helpers of the quest script bindings (0x915420 .. 0x92CAC0)

class IGObj;

// 0xD6750C (first 0xD67510): the quest objects of the quest scripts. Its dynamic initializer is
// not identified yet (defined in BasicQuest.cpp).
extern std::vector<CBasicQuest*> g_vecBasicQuest;

// sub_9186A0: the number of quests of g_vecBasicQuest (0 when it never held a block).
int BasicQuest_GetCount();

// The element sub_9154E0 compares (a DWORD, then a quest code name; the std::string at +4).
struct sQuestCodeNameEntry
{
    DWORD           m_dw00;             // +00
    std::string     m_strCodeName;      // +04
};

// sub_9154E0 (cdecl; no caller found, a sort predicate): the quest level (slot 14 of
// g_pEventGameServer, as a BYTE) of A is below the one of B. The second argument is not read.
bool QuestEntry_LessByLevel(const sQuestCodeNameEntry* pA, DWORD dwUnused,
                            const sQuestCodeNameEntry* pB);

// sub_915530 (item in ebx, object in esi; the quest scripts of 0x8A3000 ..): while the object
// has items of the kind (slot 137 InquireSameItem with 1), the slot of one (slot 137 with 0)
// is deleted (slot 140 DelItem_EXT with the count); a result other than 1 stops. eax: the last
// slot result (no caller reads it).
int QuestScript_RemoveItems(DWORD dwItem, IGObj* pObj);
