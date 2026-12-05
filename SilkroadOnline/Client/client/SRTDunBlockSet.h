#pragma once

#include <windows.h>

// SRTDunBlockSet: the dungeon block set embedded at CCharacterDependentData +0xDC (0x6C bytes).
// Constructor 0x776470, Clear 0x776200, destructor 0x7760B0; unported. Known shape: a 0x60-byte
// header object (constructor 0x772F00: two names at +0x24 / +0x40 and the state block 0x7742E0),
// then an LMap of CRTDunBlock* at +0x60 whose values Clear returns to the CRTDunBlock pool
// (CMemPool<S00007, CRTDunBlock, 100, 1>, g_dunBlockPool). The three members are the original
// functions (defined with the dungeon block port); the bytes are opaque here.
class SRTDunBlockSet
{
public:
    // 0x776470: build the header and the empty map, then Clear.
    SRTDunBlockSet();
    // 0x7760B0
    ~SRTDunBlockSet();
    // 0x776200: reset the header, return every block to the pool, empty the map.
    void Clear();

private:
    SRTDunBlockSet(const SRTDunBlockSet&);
    SRTDunBlockSet& operator=(const SRTDunBlockSet&);

    BYTE m_abyStorage[0x6C];   // opaque until CRTDunBlock and the header object are ported
};
C_ASSERT(sizeof(SRTDunBlockSet) == 0x6C);
