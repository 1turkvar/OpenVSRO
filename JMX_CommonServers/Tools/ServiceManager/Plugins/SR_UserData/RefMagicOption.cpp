#include "RefMagicOption.h"
#include "RefDataRead.h"

// 0x1002A8E0
RefMagicOption::RefMagicOption()
{
}

// 0x10027AE0
bool RefMagicOption::Parse(CRefDataParser& parser)
{
    bool bFound = false;
    REFDATA_READ_LONG(m_byService, BYTE);
    REFDATA_READ_LONG(m_dwID, DWORD);
    REFDATA_READ_STRING(m_strMOptName128);
    REFDATA_READ_STRING(m_strAttrType);
    REFDATA_READ_LONG(m_dwMLevel, DWORD);
    REFDATA_READ_FLOAT(m_fProb);
    REFDATA_READ_LONG(m_dwWeight, DWORD);
    for (int i = 0; i < 16; ++i)
    {
        REFDATA_READ_LONG(m_adwParam[i], DWORD);
    }
    for (int i = 0; i < 6; ++i)
    {
        REFDATA_READ_LONG(m_adwExcFunc[i], DWORD);
    }
    for (int i = 0; i < 10; ++i)
    {
        REFDATA_READ_STRING(m_astrAvailItemGroup[i]);
        REFDATA_READ_LONG(m_adwReqClass[i], DWORD);
    }
    m_vecList1.clear();
    m_vecList2.clear();
    return true;
}
