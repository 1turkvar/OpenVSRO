#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>
#include <map>

// Manager_D6A9B4.h: the manager 0xD6A9B4 (g_pManager_D6A9B4, GetSingleton_D6A9B4; the object
// 0xD155F4, constructed by sub_6156F0): the special spawn table of the AI nests and the monsters
// with a fixed skill damage. Its name is not known.

// An entry of the table (the vector at +0 of 0xD6A9B4, filled by sub_6157E0 ..): the entries of
// a spawn kind (+14, the low nibble) are chosen by weight (+0C).
struct AI_SPAWN_ENTRY
{
    DWORD           dw00;                   // +00
    DWORD           dwEnabled;              // +04 1
    DWORD           dw08;                   // +08 1
    float           fWeight;                // +0C
    DWORD           dwRefObjID;             // +10 the monster
    DWORD           dwKind;                 // +14 the spawn kind it replaces (low nibble)
    BYTE            byKind;                 // +18 the new low nibble of the kind
    BYTE            ab19[3];                // +19
    WORD            wFixedDamage;           // +1C the damage a skill does to the monster
    WORD            w1E;                    // +1E
    DWORD           dw20;                   // +20 1: no notice and no slot 398 (sub_615A60)
};

C_ASSERT(FIELD_OFFSET(AI_SPAWN_ENTRY, wFixedDamage) == 0x1C);

C_ASSERT(FIELD_OFFSET(AI_SPAWN_ENTRY, dw20) == 0x20);

class CManager_D6A9B4
{
public:
    // sub_6156F0 (the static constructor of 0xD155F4): asserts that there is no manager yet and
    // sets g_pManager_D6A9B4; the table is empty.
    CManager_D6A9B4();
    // sub_615760 (registered at exit): Clear, the table's buffer is freed and g_pManager_D6A9B4
    // cleared.
    ~CManager_D6A9B4();

    // sub_615860: every entry is deleted, the table emptied.
    void Clear();
    // sub_6159A0 (__fastcall in, key): an entry has the key (+00).
    BOOL HasKey(DWORD dwKey);
    // sub_6158D0 (in esi, entry pushed): the entry joins the table; FALSE (asserted) for NULL,
    // FALSE when its key is there already (the entry is not freed), else TRUE.
    BOOL AddEntry(AI_SPAWN_ENTRY* pEntry);
    // sub_615910 (in esi, weight pushed; Initialize with 50): a new entry (zeroed, 0x24 bytes)
    // for the winter snowman (InitSnowmanEntry), then AddEntry; its result.
    BOOL AddSnowmanEntry(float fWeight);

    // sub_6159E0 (in ecx, RefObjID in edx; AI::CAIHive::SpawnNests, sub_582750, sub_5830B0,
    // sub_58E5F0): an entry has the RefObjID.
    BOOL HasRefObj(DWORD dwRefObjID);
    // sub_615A20 (in ecx, RefObjID in esi): the fixed damage of the first entry of the
    // RefObjID, 0 without one (ax; the upper half of eax is the entry pointer's or 0).
    WORD GetFixedDamage(DWORD dwRefObjID);

    // sub_6157E0 (in eax; InitializeGame, which ignores eax): the table is emptied (the entries
    // are not freed); with WINTER_EVENT_2009 on the snowman entry (weight 50) is added, else
    // "Failed to InsertNewSpawnData(). Winter event 2009" (asserted, 0).
    // Provided by a later chunk: sub_615AA0 (in ecx; chunk 58) the total weight.
    void Initialize();
    // sub_615A60 (in ecx, RefObjID in esi; CGObjMob::vf398): the +0x20 value of the first entry
    // of the RefObjID, 0 without one.
    int GetEntryValue20(DWORD dwRefObjID);                      // 0x615A60
    DWORD GetTotalWeight();

public:
    std::vector<AI_SPAWN_ENTRY*>    m_vecEntry;             // +00
};

C_ASSERT(sizeof(CManager_D6A9B4) == 0x10);

// sub_615B20 (entry in edi, weight pushed; sub_615910): the entry of the monster
// MOB_EV_WINTER_SNOWMAN: weight, 20000, flags 1, kind 1, fixed damage 1, +20 1; TRUE, or the
// assert's result without the monster.
BOOL AISpawnEntry_InitSnowman(AI_SPAWN_ENTRY* pEntry, float fWeight);

// Manager_D6A9B0.h: the manager 0xD6A9B0 (g_pManager_D6A9B0, GameExtern.h; the object 0xD155E8):
// a std::map whose keys go to every player that enters the world. Its name is not known; the
// constructor / destructor bodies are the map's (sub_614B50 / sub_614E60 through the exit thunk
// sub_614BC0), the 0x34BA message handler comes with a later chunk.

class CManager_D6A9B0
{
public:
    // sub_6149E0 (__stdcall; CGObjPC::PrepareEnterWorld): the count of the entries with a value
    // (BYTE, asserted above 255), then the key of each into g_PCDataStream. The caller ignores
    // eax.
    void WriteToPCDataStream();

public:
    std::map<DWORD, void*>  m_map;      // +00
};
