#pragma once

#include <windows.h>
#include <vector>

class CFStream;
class CRefBlock;

// CRefDungeon (vftable 0xAF9950, 0x1C bytes; PathFindEngine\AIDataCommon.h): the AI navigation
// data of a dungeon region: its blocks and, for every pair of blocks, the portal cell of the
// current block on the fastest way to the destination block (block count x block count WORDs).
class CRefDungeon
{
public:
    // sub_555A20 (__stdcall)
    CRefDungeon();
    // CRefDungeon::dtor 0x555A80 (deleting destructor vf00 0x555DB0): only the block vector;
    // the blocks and the table are freed by Release.
    virtual ~CRefDungeon();                                                         // 0

    // vf01 (0x555AF0): the region ID, dwBlockCount empty block slots and the table.
    // Returns the table.
    virtual WORD* Create(WORD wRegionID, DWORD dwBlockCount);                      // 1
    // vf02 (0x555B40): every block released and deleted, the slots and the table freed.
    virtual void Release();                                                         // 2
    // 0x559000 (ReturnConst_0_5, shared by unrelated vtables): 0.
    virtual int Slot03(DWORD dw1, DWORD dw2);                                       // 3
    // vf04 (0x555C40): the block, NULL for an ID out of range.
    virtual CRefBlock* GetBlock(DWORD dwBlockID);                                   // 4
    // vf05 (0x555CA0): the portal cell of the current block on the fastest way to the
    // destination block (the WORD of the table); -1 after an assert for a block out of range.
    virtual int GetFastestCell(DWORD dwCurBlockID, DWORD dwDestBlockID);            // 5

    WORD GetRegionID() const { return m_wRegionID; }
    DWORD GetBlockCount() const { return (DWORD)m_vecBlock.size(); }

public:
    WORD                        m_wRegionID;            // +04
    std::vector<CRefBlock*>     m_vecBlock;             // +08
    WORD*                       m_pwFastestCell;        // +18 [dest block][cur block]
};

C_ASSERT(FIELD_OFFSET(CRefDungeon, m_wRegionID) == 0x04);
C_ASSERT(FIELD_OFFSET(CRefDungeon, m_vecBlock) == 0x08);
C_ASSERT(FIELD_OFFSET(CRefDungeon, m_pwFastestCell) == 0x18);
C_ASSERT(sizeof(CRefDungeon) == 0x1C);

// sub_555CE0 (dungeon in ecx; __cdecl stream): a CRefBlock per slot (its ID must be the slot
// index, else an assert), then the table. Returns the stream.
CFStream& operator>>(CFStream& file, CRefDungeon& dungeon);
