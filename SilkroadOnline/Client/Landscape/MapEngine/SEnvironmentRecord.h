#pragma once

// SEnvironmentRecord: one environment of environment.ifo (the value of SWorld::m_named67EA
// "m_cEnvironmentList", by id; no RTTI, the name is ours). 0x398 bytes, plain heap: made by
// SWorld::LoadEnvironmentAndObjectInfo (0xA291A0: operator new(0x398), the constructor 0xA24CD0, the
// serialiser 0xA1B650), deleted by SWorld::ResetWorldCaches (0xA26A30: the destructor 0xA08D20, then
// free). A name, two 40-character texts, the group name of the file's group table and the day-time
// key tracks (Catmull-Rom splines of colours / scalars) SWorld::UpdateEnvironment (0xA1BAF0, F3) samples
// at the time of day; F3 names the tracks by what they drive (until then by their offset).

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"              // LString
#include "client/SCameraVecTrack.h"
#include "client/SCameraScalarTrack.h"

class CJArchiveFm;

struct SEnvironmentRecord
{
    // The environment.ifo versions the serialiser knows (the header's third DWORD byte-swapped: "1001"
    // ...). Older files miss tracks; the serialiser gives those default keys.
    enum
    {
        VERSION_1001 = 0x31303031,  // trackS340 in the file
        VERSION_1002 = 0x31303032,  // trackV1F4 / trackV228 / trackS36C in the file
        VERSION_1003 = 0x31303033,  // trackV1C0 in the file
    };

    // 0xA24CD0 (348 bytes): the strings empty, every track empty (the out-of-line track constructors
    // 0xA1BA30 / 0xA1BA90); the texts are left as they are.
    SEnvironmentRecord() {}
    // 0xA08D20 (865 bytes): the members' own (the track vectors, then the strings 0x84B0D0).

    // 0xA1B650 (977 bytes; a free __stdcall (ar, record, version) function in the original): writing,
    // the name, the two texts and the tracks; reading, the same for dwVersion (the default keys of the
    // tracks older versions lack). strGroup is not in the record's part of the file.
    void Serialize(CJArchiveFm& ar, DWORD dwVersion);

    LString             strName;        // +0x000
    char                achText1C[40];  // +0x01C length-prefixed in the file
    char                achText44[40];  // +0x044 length-prefixed in the file
    LString             strGroup;       // +0x06C the name of the group (environment.ifo's group table) that lists the record
    SCameraVecTrack     trackV088;      // +0x088
    SCameraVecTrack     trackV0BC;      // +0x0BC
    SCameraVecTrack     trackV0F0;      // +0x0F0
    SCameraVecTrack     trackV124;      // +0x124
    SCameraVecTrack     trackV158;      // +0x158
    SCameraVecTrack     trackV18C;      // +0x18C
    SCameraVecTrack     trackV1C0;      // +0x1C0 (0, 0, 0) at 0 and 1 before VERSION_1003
    SCameraVecTrack     trackV1F4;      // +0x1F4 (1, 1, 1) at 0 and 1 before VERSION_1002
    SCameraVecTrack     trackV228;      // +0x228 (1, 1, 1) at 0 and 1 before VERSION_1002
    SCameraScalarTrack  trackS25C;      // +0x25C
    SCameraScalarTrack  trackS288;      // +0x288
    SCameraVecTrack     trackV2B4;      // +0x2B4
    SCameraScalarTrack  trackS2E8;      // +0x2E8
    SCameraScalarTrack  trackS314;      // +0x314
    SCameraScalarTrack  trackS340;      // +0x340 1 at 0 and 1 before VERSION_1001
    SCameraScalarTrack  trackS36C;      // +0x36C 1 at 0 and 1 before VERSION_1002
};

C_ASSERT(offsetof(SEnvironmentRecord, strName)   == 0x000);
C_ASSERT(offsetof(SEnvironmentRecord, achText1C) == 0x01C);
C_ASSERT(offsetof(SEnvironmentRecord, achText44) == 0x044);
C_ASSERT(offsetof(SEnvironmentRecord, strGroup)  == 0x06C);
C_ASSERT(offsetof(SEnvironmentRecord, trackV088) == 0x088);
C_ASSERT(offsetof(SEnvironmentRecord, trackV0BC) == 0x0BC);
C_ASSERT(offsetof(SEnvironmentRecord, trackV0F0) == 0x0F0);
C_ASSERT(offsetof(SEnvironmentRecord, trackV124) == 0x124);
C_ASSERT(offsetof(SEnvironmentRecord, trackV158) == 0x158);
C_ASSERT(offsetof(SEnvironmentRecord, trackV18C) == 0x18C);
C_ASSERT(offsetof(SEnvironmentRecord, trackV1C0) == 0x1C0);
C_ASSERT(offsetof(SEnvironmentRecord, trackV1F4) == 0x1F4);
C_ASSERT(offsetof(SEnvironmentRecord, trackV228) == 0x228);
C_ASSERT(offsetof(SEnvironmentRecord, trackS25C) == 0x25C);
C_ASSERT(offsetof(SEnvironmentRecord, trackS288) == 0x288);
C_ASSERT(offsetof(SEnvironmentRecord, trackV2B4) == 0x2B4);
C_ASSERT(offsetof(SEnvironmentRecord, trackS2E8) == 0x2E8);
C_ASSERT(offsetof(SEnvironmentRecord, trackS314) == 0x314);
C_ASSERT(offsetof(SEnvironmentRecord, trackS340) == 0x340);
C_ASSERT(offsetof(SEnvironmentRecord, trackS36C) == 0x36C);
C_ASSERT(sizeof(SEnvironmentRecord) == 0x398);
