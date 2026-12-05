#pragma once

#include <windows.h>
#include <stddef.h>

// SEFStaticEmit (RTTI .?AUSEFStaticEmit@@ through SEEParameter<SEFStaticEmit>; 20 bytes). The
// settings of a "StaticEmit" source (the static emitter of an effect node): four integers and a
// float, read and written as one block. Defaults (CEFCStaticEmit) {0, 1, 1, 1, 1.0f}.
struct SEFStaticEmit
{
    DWORD   dwValue0;   // +00
    DWORD   dwValue1;   // +04
    DWORD   dwValue2;   // +08
    DWORD   dwValue3;   // +0C
    float   fValue4;    // +10
};

C_ASSERT(sizeof(SEFStaticEmit) == 0x14);
