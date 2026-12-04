#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LString / LWString
#include "STimeCheck.h"

struct SGWndRuntimeClass;

// SClientSettings: the client settings of CGame (embedded at CGame+0x6F8, global 0x00EED578; the
// inlined accessor 0x4F9CA0 returns its address). No RTTI; name ours. 0x1F0 bytes (CGame's string
// checker pointer follows at +0x8E8). Constructor 0x503360, destructor 0x838B80 (the member
// destructors only: the strings in reverse order, STimeCheck's empty one). The start-up option
// loader (CGame 0x8469C0) and the pack-file opener (CGame 0x83A7A0) fill most of it; only the fields
// with ported readers or writers are named.
struct SClientSettings
{
    // 0x503360
    SClientSettings();

    DWORD                dw000;                   // +0x000 .. +0x00C untouched by the constructor
    DWORD                dw004;
    DWORD                dw008;
    DWORD                dw00C;
    LWString             wstr010;                 // +0x010
    DWORD                dw02C;                   // +0x02C 0
    LWString             wstr030;                 // +0x030
    LString              str04C;                  // +0x04C
    LString              str068;                  // +0x068
    int                  n084;                    // +0x084 -1
    LString              str088;                  // +0x088
    LString              strMediaPath;            // +0x0A4 the data root ("%stextdata\\..." prefix)
    LString              strGraphicDriverDate;    // +0x0C0 appended to the crash report after "Graphic Driver Date : "
    SYSTEMTIME           stGraphicDriverDate;     // +0x0DC last write time (local) of the display driver file
                                                  //        (ReadGraphicDriverDate 0x83B1E0); a year below 2004
                                                  //        (and nonzero): the old-driver warning dialog
    BYTE                 bCheckGraphicDriver;     // +0x0EC 1: CGame::Initialize checks the driver date; the
                                                  //        warning dialog's check box clears it (Setting\Exception.dat)
    BYTE                 abReserved0ED[3];        // +0x0ED
    DWORD                dwValue0F0;              // +0x0F0 its last decimal digit starts the crash dump file name
    DWORD                dw0F4;                   // +0x0F4
    STimeCheck           timeCheck;               // +0x0F8 armed with 30 by CGame's start-up
    DWORD                dw114;                   // +0x114
    DWORD                dwValue118;              // +0x118 crash dump file name and the first SilkErrSender argument
    DWORD                dw11C;                   // +0x11C
    DWORD                dw120;                   // +0x120
    SGWndRuntimeClass*   pStartProcessClass;      // +0x124 the first process (CGame::InitializeGame queues it)
    BYTE                 bForceWindowed;          // +0x128 windowed layout regardless of SGameOptions::bWindowed
    BYTE                 by129;                   // +0x129 1
    BYTE                 by12A;                   // +0x12A
    BYTE                 by12B;                   // +0x12B 1
    BYTE                 by12C;                   // +0x12C 1
    BYTE                 by12D;                   // +0x12D 1
    BYTE                 by12E;                   // +0x12E 1
    BYTE                 bLodDebug;               // +0x12F with bLodDebugTarget: log the selected object's LOD change
    BYTE                 bLodDebugTarget;         // +0x130
    BYTE                 abReserved131[3];        // +0x131
    float                fLodHeightFactor;        // +0x134 LOD scale = factor * scaled height + bias (-0.09)
    float                fLodHeightBias;          // +0x138 (1.3)
    LString              strDebugText;            // +0x13C last debug line (the LOD log target)
    DWORD                dw158;                   // +0x158 1 (set by CGame's constructor)
    DWORD                dw15C;                   // +0x15C 62 (set by CGame's constructor)
    DWORD                dwLanguage;              // +0x160 text-table language column / CStringCheck language;
                                                  //        WinMain sets 5; the second SilkErrSender argument
    LString              str164;                  // +0x164 the data path in Media.pk2 (CGame::LoadRegionCodes reads
                                                  //        <str164>textdataegioncode.txt)
    LString              str180;                  // +0x180
    LString              str19C;                  // +0x19C
    LString              str1B8;                  // +0x1B8
    LString              str1D4;                  // +0x1D4
};
C_ASSERT(sizeof(SClientSettings) == 0x1F0);
C_ASSERT(offsetof(SClientSettings, wstr010)              == 0x010);
C_ASSERT(offsetof(SClientSettings, dw02C)                == 0x02C);
C_ASSERT(offsetof(SClientSettings, wstr030)              == 0x030);
C_ASSERT(offsetof(SClientSettings, str04C)               == 0x04C);
C_ASSERT(offsetof(SClientSettings, str068)               == 0x068);
C_ASSERT(offsetof(SClientSettings, n084)                 == 0x084);
C_ASSERT(offsetof(SClientSettings, str088)               == 0x088);
C_ASSERT(offsetof(SClientSettings, strMediaPath)         == 0x0A4);
C_ASSERT(offsetof(SClientSettings, strGraphicDriverDate) == 0x0C0);
C_ASSERT(offsetof(SClientSettings, stGraphicDriverDate)  == 0x0DC);
C_ASSERT(offsetof(SClientSettings, bCheckGraphicDriver)  == 0x0EC);
C_ASSERT(offsetof(SClientSettings, dwValue0F0)           == 0x0F0);
C_ASSERT(offsetof(SClientSettings, timeCheck)            == 0x0F8);
C_ASSERT(offsetof(SClientSettings, dwValue118)           == 0x118);
C_ASSERT(offsetof(SClientSettings, pStartProcessClass)   == 0x124);
C_ASSERT(offsetof(SClientSettings, bForceWindowed)       == 0x128);
C_ASSERT(offsetof(SClientSettings, bLodDebug)            == 0x12F);
C_ASSERT(offsetof(SClientSettings, bLodDebugTarget)      == 0x130);
C_ASSERT(offsetof(SClientSettings, fLodHeightFactor)     == 0x134);
C_ASSERT(offsetof(SClientSettings, fLodHeightBias)       == 0x138);
C_ASSERT(offsetof(SClientSettings, strDebugText)         == 0x13C);
C_ASSERT(offsetof(SClientSettings, dw158)                == 0x158);
C_ASSERT(offsetof(SClientSettings, dwLanguage)           == 0x160);
C_ASSERT(offsetof(SClientSettings, str164)               == 0x164);
C_ASSERT(offsetof(SClientSettings, str1D4)               == 0x1D4);
