#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

class CMsgStreamBuffer;

// SItemOperation: the item operation message the interface builds on the stack and serialises into
// request 0x7034 (index: SItemMoveMsg / Construct272 / Destruct272; no RTTI, name ours). 0x110 bytes.
// The constructor zeroes three vectors (+0x1C, +0x68, +0x78), builds the sub-objects at +0x18 / +0x88
// and an empty narrow string at +0xF4; the destructor releases them. Only the fields the use-item path
// writes are named; the move path (CGInterface::SendItemMovePacket 0x7950B0) fills the rest.
struct SItemOperation
{
    // 0x795020
    SItemOperation();
    // 0x790400
    ~SItemOperation();
    // 0x7923A0 (index SerializeItemOperation): write the operation into pMsg (nMode 0: as a request).
    void Serialize(CMsgStreamBuffer* pMsg, int nMode);

    BYTE  byOperation;            // +0x000 the operation code (42: use a summon scroll from the inventory)
    BYTE  abyPad001[3];
    BYTE  bySourceSlot;           // +0x004 the source slot (inventory slots after the 13 equipment slots)
    BYTE  abyReserved005[0x10B];  // +0x005 .. +0x10F the vectors, sub-objects and string (see above)
};

C_ASSERT(sizeof(SItemOperation) == 0x110);
C_ASSERT(offsetof(SItemOperation, bySourceSlot) == 0x004);
