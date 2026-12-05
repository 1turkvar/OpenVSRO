#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof

// SGInterfaceActionBinding: the record CGInterface's action map (+0x4D0, LMap<DWORD, this*>) points
// at. GetActionBindingValue 0x789300 reads the primary (+0x34) and secondary (+0x38) values; the
// producer is not ported, so no sizeof claim.
struct SGInterfaceActionBinding
{
    BYTE  reserved_00[0x34];   // +0x00 .. +0x33
    DWORD dwPrimaryValue;      // +0x34 side 0
    DWORD dwSecondaryValue;    // +0x38 side 1
};
C_ASSERT(offsetof(SGInterfaceActionBinding, dwPrimaryValue)   == 0x34);
C_ASSERT(offsetof(SGInterfaceActionBinding, dwSecondaryValue) == 0x38);
