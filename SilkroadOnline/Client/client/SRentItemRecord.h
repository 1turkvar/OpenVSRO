#pragma once

#include <windows.h>
#include <stddef.h>         // offsetof
#include <time.h>           // __time32_t, struct tm, _localtime32_s

// SRentItemRecord: one row of refrentitem.txt (data type 99 of CGlobalDataManager::LoadData:
// operator new(0x68)), filed by the item code name in the hash at +0x4B8. Plain values (its
// destructor is the empty 0x8BA770). No vptr, name ours; the setters are also used by the rental
// item state of the inventory (0x8BB130, 0x8BBF10).
struct SRentItemRecord
{
    __int64     n64Duration;    // +00 rent flag 2: the duration in seconds (column minutes x 60)
    WORD        wValue08;       // +08
    WORD        wValue0A;       // +0A
    DWORD       dwFlags;        // +0C rent flags (bit 0: the period columns follow)
    DWORD       dwValue10;      // +10 3 by default
    __time32_t  tBegin;         // +14
    __time32_t  tEnd;           // +18
    struct tm   tmBegin;        // +1C local time of tBegin
    struct tm   tmEnd;          // +40 local time of tEnd
    DWORD       dwValue64;      // +64

    // 0x8BA750
    SRentItemRecord()
        : n64Duration(0)
        , wValue08(0)
        , wValue0A(0)
        , dwFlags(0)
        , dwValue10(3)
    {
    }

    // 0x8BA7E0
    void AddFlags(DWORD dwAdd)
    {
        dwFlags |= dwAdd;
    }
    // 0x8BA800 / 0x8BA810
    void SetValue08(WORD wValue)
    {
        wValue08 = wValue;
    }
    void SetValue0A(WORD wValue)
    {
        wValue0A = wValue;
    }
    // 0x8BA820
    void SetDuration(__int64 n64Seconds)
    {
        n64Duration = n64Seconds;
    }
    // 0x8BA830: the period and its local times.
    void SetPeriod(__time32_t tBeginTime, __time32_t tEndTime)
    {
        tBegin = tBeginTime;
        tEnd = tEndTime;
        _localtime32_s(&tmBegin, &tBegin);
        _localtime32_s(&tmEnd, &tEnd);
    }
};

C_ASSERT(offsetof(SRentItemRecord, dwFlags)   == 0x0C);
C_ASSERT(offsetof(SRentItemRecord, tBegin)    == 0x14);
C_ASSERT(offsetof(SRentItemRecord, tmBegin)   == 0x1C);
C_ASSERT(offsetof(SRentItemRecord, tmEnd)     == 0x40);
C_ASSERT(offsetof(SRentItemRecord, dwValue64) == 0x64);
C_ASSERT(sizeof(SRentItemRecord) == 0x68);
