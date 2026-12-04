#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof

// SPartyMatchRequestView: the party-match join request a CIFMessageBox of type MSGBOX_PARTYMATCH_JOIN
// (14) receives as its "default" parameter (CIFMessageBox::SetupMessageBox). Only the fields the box
// reads are named. Typed view; no sizeof claim.
struct SPartyMatchRequestView
{
    BYTE  reserved_00[0x08];  // +0x00 .. +0x07
    BYTE  byLevel;            // +0x08 shown as "%d(%d)" with byMaxLevel
    BYTE  byMaxLevel;         // +0x09
    BYTE  reserved_0A[0x02];  // +0x0A
    DWORD dwRefObjId;         // +0x0C character record of the requester (its country: the race text)
    BYTE  reserved_10[0x1C];  // +0x10 .. +0x2B
    DWORD dwParam1;           // +0x2C kept in CIFMessageBox::m_dwRequestParam1
    DWORD dwParam2;           // +0x30 kept in CIFMessageBox::m_dwRequestParam2
};
C_ASSERT(offsetof(SPartyMatchRequestView, byLevel)    == 0x08);
C_ASSERT(offsetof(SPartyMatchRequestView, dwRefObjId) == 0x0C);
C_ASSERT(offsetof(SPartyMatchRequestView, dwParam1)   == 0x2C);
C_ASSERT(offsetof(SPartyMatchRequestView, dwParam2)   == 0x30);
