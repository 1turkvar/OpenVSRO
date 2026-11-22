#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>
#include <vector>

#include "SR_GameServer/GObjPC_TailHelpers.h"      // GAMEWORLD_CREATE_REQUEST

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
    BYTE                        m_ab00[0x50];       // +0000
    std::string                 m_str50;            // +0050
    BYTE                        m_ab6C[0x34];       // +006C
    DWORD                       m_dwFlags;          // +00A0 the flags of the quest being set up
    BYTE                        m_abA4[0x2ED0];     // +00A4
    std::vector<std::string>    m_vec2F74;          // +2F74
    std::vector<std::string>    m_vec2F84;          // +2F84
    std::vector<std::string>    m_vec2F94;          // +2F94
    std::vector<std::string>    m_vec2FA4;          // +2FA4
    std::vector<std::string>    m_vec2FB4;          // +2FB4
    std::map<DWORD, DWORD>      m_map2FC4;          // +2FC4 4-byte key and value (sub_92D3C0)
    IGObj*                      m_pPlayer;          // +2FD0 the player the quest script runs for
    BYTE                        m_ab2FD4[0x0C];     // +2FD4
};

C_ASSERT(FIELD_OFFSET(sQuestScriptBlock, m_str50) == 0x50);
C_ASSERT(FIELD_OFFSET(sQuestScriptBlock, m_dwFlags) == 0xA0);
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
    float                       m_afPos[3];         // +078C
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
C_ASSERT(FIELD_OFFSET(CQuestScriptData, m_afPos) == 0x78C);
C_ASSERT(FIELD_OFFSET(CQuestScriptData, m_nNpcSpawnCount) == 0x7A4);
C_ASSERT(FIELD_OFFSET(CQuestScriptData, m_Block) == 0x7A8);
C_ASSERT(FIELD_OFFSET(CQuestScriptData, m_ListA) == 0x3788);
C_ASSERT(FIELD_OFFSET(CQuestScriptData, m_ListB) == 0x37B0);
C_ASSERT(FIELD_OFFSET(CQuestScriptData, m_strKind) == 0x37D8);
C_ASSERT(sizeof(CQuestScriptData) == 0x3804);

// 0xC826F4: the quest scripts' data. 0xC82780: the event scripts' data.
extern CQuestScriptData* g_pQuestScriptData;
extern CQuestScriptData* g_pEventScriptData;
