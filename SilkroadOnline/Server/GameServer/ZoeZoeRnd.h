#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>

// ZoeZoeRnd.cpp: CZoeZoeRnd (vftable 0xAFE168, 0x10 bytes), a chance roll that evens out its
// results: every key keeps a bias that the next roll of the key is measured against (the skill
// block's +0x04 with the keys of the roll kinds, CBattleArenaInfo +0x44 with the key 1111).

class CZoeZoeRnd
{
public:
    // sub_599BE0 (Provided by chunk 10): the vftable and the empty map.
    CZoeZoeRnd();
    // sub_599C40 (CZoeZoeRnd::vf00 0x599DE0 is the deleting destructor): the map is cleared,
    // then destroyed (sub_599E00). eax: the map destructor's result (the callers are
    // destructors).
    virtual ~CZoeZoeRnd();                                  // 0

    // sub_599CC0 (chance in eax, this pushed, key pushed; Provided by chunk 11): 1 at a chance
    // of 100 or more, 0 at 0; else a roll of rand() % 101 against the key's bias.
    BOOL Roll(int nChance, DWORD dwKey);

public:
    std::map<DWORD, int>    m_mapBias;      // +04 key -> bias (sub_5A2180 inserts)
};

C_ASSERT(FIELD_OFFSET(CZoeZoeRnd, m_mapBias) == 0x04);
C_ASSERT(sizeof(CZoeZoeRnd) == 0x10);
