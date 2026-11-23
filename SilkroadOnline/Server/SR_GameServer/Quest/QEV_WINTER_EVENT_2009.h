#pragma once
#include <winsock2.h>
#include <windows.h>
#include <map>
#include <set>
#include <string>
#include <vector>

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

// The reward of a quest (0x3DC bytes, packed; new'd by the quest objects that keep one, e.g.
// CQNO_WC_SOLDIER_SO_1 +0x30, and by the quest script setup sub_8703A0). The constructor is
// sub_869410 (chunk 88), the destructor sub_871CF0 (chunk 120; it frees the items of both maps).
// The scalars come from the _RefQuestReward row of the quest (CQNO_WC_SOLDIER_SO_1::LoadReward).
#pragma pack(push, 1)
struct sQuestReward
{
    typedef std::map<DWORD, sQuestRewardItem*> ItemMap;
    typedef std::map<DWORD, std::vector<sQuestRewardGroupItem*>*> GroupMap;

    // sub_869410 (__stdcall, chunk 88): the string and both maps constructed, the 13 DWORDs
    // zeroed, the string cleared, the BYTEs zeroed, both maps emptied (without freeing), the
    // 0x320 bytes and both DWORD arrays zeroed, +0x3DB zero.
    sQuestReward();
    // sub_871CF0 (__stdcall, chunk 120).
    ~sQuestReward();

    DWORD       m_adw00[8];         // +000
    int         m_nGold;            // +020 dw08 of the row, at most 10000000 when given
    int         m_nExp;             // +024 dw0C
    int         m_nSPExp;           // +028 dw10
    DWORD       m_dwSkillPoint;     // +02C dw14
    int         m_n30;              // +030 n18
    std::string m_strQuestCodeName; // +034
    BYTE        m_by50;             // +050 b38
    BYTE        m_byItemCount;      // +051 b05
    BYTE        m_byType;           // +052 b04: 1 the player's choice (event 60)
    ItemMap     m_mapItem;          // +053
    GroupMap    m_mapGroup;         // +05F element type from the destructor sub_871CF0
    DWORD       m_aadwSlotItem[10][20]; // +06B the item code names of the 10 reward slots
    DWORD       m_adw38B[10];       // +38B the counts of the reward slots
    DWORD       m_adw3B3[10];       // +3B3 the slot kinds: 1 entry 0, 2 by the weapon type
    BYTE        m_by3DB;            // +3DB b39
};
#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(sQuestReward, m_nGold) == 0x20);
C_ASSERT(FIELD_OFFSET(sQuestReward, m_strQuestCodeName) == 0x34);
C_ASSERT(FIELD_OFFSET(sQuestReward, m_mapItem) == 0x53);
C_ASSERT(FIELD_OFFSET(sQuestReward, m_aadwSlotItem) == 0x6B);
C_ASSERT(FIELD_OFFSET(sQuestReward, m_by3DB) == 0x3DB);
C_ASSERT(sizeof(sQuestReward) == 0x3DC);
