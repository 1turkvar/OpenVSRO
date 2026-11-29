#pragma once

// ActionWndRecord.h: SActionWndRecord, the data part of CActionWndData (ActionWndData.h). No RTTI;
// name ours. actionwnddata.txt has only two commented data lines (7 columns: ID, 1, name, UIIT
// text key, icon path, 1, 5), no column names. Member names ours from CIFAction 0x6A4870 (through
// GetData 0x976D70): dwEnable (not 0: the action gets a slot), strUIITStrID (looked up in the
// text table, 0x8C9BB0, for the slot; except ID 1015), strIconPath (the slot icon), dwSlotTab (the
// slot group 1..4, else assert "Slot Overflow", IFAction.cpp line 198) and dwSlotIndex (the slot
// in that group). Read never fills strUIITStrID: see CL-015.
// Implicit constructor 0x976D80 / destructor 0x976DA0 (out-of-line; the destructor is called by
// CActionWndData's, the constructor copy has no caller).

#include <windows.h>

#include "BSLib/PoolStl.h"          // LString, LWString

// SActionWndRecord (0x48)
struct SActionWndRecord
{
    DWORD       dwID;               // +00 column 1 (the key)
    DWORD       dwEnable;           // +04 column 2
    LWString    strUIITStrID;       // +08 (column 4 in the file; not read, CL-015)
    LString     strIconPath;        // +24 column 5
    DWORD       dwSlotTab;          // +40 column 6
    DWORD       dwSlotIndex;        // +44 column 7
};

C_ASSERT(FIELD_OFFSET(SActionWndRecord, strUIITStrID) == 0x08);
C_ASSERT(FIELD_OFFSET(SActionWndRecord, strIconPath) == 0x24);
C_ASSERT(FIELD_OFFSET(SActionWndRecord, dwSlotTab) == 0x40);
C_ASSERT(sizeof(SActionWndRecord) == 0x48);
