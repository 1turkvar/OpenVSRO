#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LVector / LString

// SBufStatusEntry: an entry of the buff-status table (owner unported) that LookupBufStatusByName
// (0x82F2B0) returns. Only its parameter vector at +0x2C is read by the ported callers; no sizeof claim.
struct SBufStatusEntry
{
    BYTE               abHeader[0x2C];    // +0x00 .. +0x2B (not read)
    LVector<int>::Type vecParams;         // +0x2C the parameters ([0] = the pet inventory bonus)
};
C_ASSERT(offsetof(SBufStatusEntry, vecParams) == 0x2C);

// 0x82F2B0 (free, stdcall `retn 8`): the entry of the buff named *pName; dwCode is not read.
extern SBufStatusEntry* __stdcall LookupBufStatusByName(DWORD dwCode, const LString* pName);
