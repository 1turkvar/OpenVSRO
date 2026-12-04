#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// STimeCheck: a tick-count record of the client settings (SClientSettings+0xF8; CGame's start-up
// arms it with 30). No RTTI; name ours. Only the constructor and Start are recovered; the readers
// of the counters are not ported, so the fields keep neutral names. 0x1C bytes (Start writes +0x18).
struct STimeCheck
{
    // 0x8B0070: the first six dwords cleared (dwArmed is left alone; the owner is static storage).
    STimeCheck();
    // 0x8B00A0: remember dwInterval and the current tick, clear the count; FALSE when
    // 1000 * dwInterval / 1440 is 0 (the record is not armed), else also clear dw0C and arm it.
    BOOL Start(DWORD dwInterval);

    DWORD dwInterval;     // +0x00
    DWORD dwStartTick;    // +0x04 GetTickCount at Start
    DWORD dwCount;        // +0x08
    DWORD dw0C;           // +0x0C
    DWORD dw10;           // +0x10
    DWORD dw14;           // +0x14
    DWORD dwArmed;        // +0x18 1 after a successful Start
};
C_ASSERT(sizeof(STimeCheck) == 0x1C);
C_ASSERT(offsetof(STimeCheck, dwArmed) == 0x18);
