#pragma once
#include <winsock2.h>
#include <windows.h>
#include <set>
#include <string>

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
