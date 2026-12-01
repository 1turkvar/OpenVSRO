#include "client/Data/EventData.h"

#include "gfx/gfxmainframe/StringProcessW.h"

// 0x8EC030
SEventData::SEventData()
{
    dwID = 0;
}

// 0x8EC050
void SEventData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strUnused;
    pLine->ReadToken(&strUnused, pSeparators, true, false);
    pLine->ReadToken(&strColumn3, pSeparators, true, false);
}
