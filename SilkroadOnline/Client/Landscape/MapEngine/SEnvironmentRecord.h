#pragma once

// SEnvironmentRecord: one environment of environment.ifo (the value of SWorld::m_named67EA
// "m_cEnvironmentList", by id; no RTTI, the name is ours). 0x398 bytes, plain heap: made by
// SWorld::LoadEnvironmentAndObjectInfo (0xA291A0: operator new(0x398), the constructor 0xA24CD0, the
// serialiser 0xA1B650), deleted by SWorld::ResetWorldCaches (0xA26A30: the destructor 0xA08D20, then
// free). The members (interpolated tracks: vectors of 8- and 16-byte keys) are F3's; until then the
// constructor and the destructor are declared here and unported.

#include <windows.h>

struct SEnvironmentRecord
{
    // 0xA24CD0 (F3, unported)
    SEnvironmentRecord();
    // 0xA08D20 (865 bytes, F3, unported): the track vectors freed.
    ~SEnvironmentRecord();

    BYTE    abUnrecovered[0x398];   // +0x000 (F3)
};

C_ASSERT(sizeof(SEnvironmentRecord) == 0x398);
