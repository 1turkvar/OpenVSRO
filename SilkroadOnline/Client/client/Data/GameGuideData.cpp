#include "client/Data/GameGuideData.h"

#include "gfx/gfxmainframe/StringProcessW.h"

// 0x977CF0
CGameGuideData::CGameGuideData()
{
}

// 0x977B50
CGameGuideData::~CGameGuideData()
{
}

// 0x977030
SGameGuideRecord* CGameGuideData::GetData()
{
    return &m_Data;
}

// 0x978020. BUG(CL-015): the three string columns are read into the temporary only (the last
// two emptied after the read); the record's strings stay empty.
DWORD CGameGuideData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    m_Data.dwID = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.byColumn4 = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.dwColumn5 = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    strToken.erase(0, LWString::npos);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    strToken.erase(0, LWString::npos);
    return m_Data.dwID;
}
