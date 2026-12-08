#include "RefQuest.h"
#include "RefDataRead.h"

// 0x1002A810
RefQuest::RefQuest()
{
}

// 0x10027990
bool RefQuest::Parse(CRefDataParser& parser)
{
    bool bFound = false;
    REFDATA_SKIP_LONG();    // Service
    REFDATA_READ_LONG(m_dwID, DWORD);
    REFDATA_READ_STRING(m_strCodeName);
    REFDATA_READ_LONG(m_byLevel, BYTE);
    REFDATA_SKIP_STRING();  // the description
    REFDATA_READ_STRING(m_strNameString);
    REFDATA_READ_STRING(m_strPayString);
    REFDATA_READ_STRING(m_strContentsString);
    REFDATA_READ_STRING(m_strPayContents);
    REFDATA_READ_STRING(m_strNoticeNPC);
    m_strNoticeCondition = parser.ReadString(bFound);
    return bFound;
}
