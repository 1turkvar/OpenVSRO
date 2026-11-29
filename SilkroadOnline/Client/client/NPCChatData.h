#pragma once

// NPCChatData.h: CNPCChatData, one row of npcchat.txt (the two speech-bubble texts of an NPC).
// Obj NPCChatData.cpp (0x97B6C0..0x97B840; SetOwnerID 0x97B600 lies in the MessageTipData.cpp
// range before it). Created and read by the data loader 0x952890 (GlobalDataManager.cpp, data
// type 21: new 0x5C): the owner code name Read returns is looked up among the objects (0x9461A0);
// found, its ID goes to SetOwnerID and the row is filed under it, else the row is deleted.

#include <windows.h>

#include "client/NPCChatRecord.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CNPCChatData (vftable 0xDE113C, 1 slot), size 0x5C.
class CNPCChatData
{
public:
    // 0x97B7F0 (the owner ID is not initialised)
    CNPCChatData();
    // 0x97B6C0 (scalar deleting dtor 0x97B820)
    virtual ~CNPCChatData();                                                    // 0

    // 0x97B600. eax: dwOwnerID (the argument register reused; no caller reads it), void here.
    void SetOwnerID(DWORD dwOwnerID);
    // 0x97B6D0: the three string columns after the Service column. Returns the owner code name.
    LWString* Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SNPCChatRecord m_Data;      // +04
};

C_ASSERT(sizeof(CNPCChatData) == 0x5C);
