#pragma once

// NPCChatRecord.h: SNPCChatRecord, the data part of CNPCChatData (NPCChatData.h). No RTTI; name
// ours, member names from the npcchat.txt header ("//Service OwnerCodeName_128 msg1_strid_128
// msg2_strid_128"). Implicit constructor 0x97B610 (out-of-line copy without caller, in the
// MessageTipData.cpp range; inlined in CNPCChatData's), destructor inline.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString

// SNPCChatRecord (0x58)
struct SNPCChatRecord
{
    DWORD       dwOwnerID;          // +00 the owner's object ID (set by the loader, SetOwnerID)
    LWString    strOwnerCodeName;   // +04 OwnerCodeName_128 (NPC code name)
    LWString    strMsg1StrID;       // +20 msg1_strid_128 (text table key)
    LWString    strMsg2StrID;       // +3C msg2_strid_128 (text table key)
};

C_ASSERT(FIELD_OFFSET(SNPCChatRecord, strMsg1StrID) == 0x20);
C_ASSERT(sizeof(SNPCChatRecord) == 0x58);
