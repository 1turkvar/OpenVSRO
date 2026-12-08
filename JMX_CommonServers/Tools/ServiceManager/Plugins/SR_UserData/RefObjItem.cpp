#include "RefObjItem.h"
#include "RefDataRead.h"

// 0x10032680
RefObjItem::RefObjItem()
{
}

// 0x10026AF0
bool RefObjItem::Parse(CRefDataParser& parser)
{
    bool bFound = false;
    if (!RefObjCommon::Parse(parser))
        return false;
    REFDATA_READ_LONG(m_dwMaxStack, DWORD);
    REFDATA_READ_LONG(m_dwReqGender, DWORD);
    REFDATA_READ_LONG(m_dwReqStr, DWORD);
    REFDATA_READ_LONG(m_dwReqInt, DWORD);
    REFDATA_READ_LONG(m_byItemClass, BYTE);
    REFDATA_READ_LONG(m_dwSetID, DWORD);
    REFDATA_READ_LONG(m_dwDur_L, DWORD);
    REFDATA_READ_LONG(m_dwDur_U, DWORD);
    REFDATA_READ_FLOAT(m_fPD_L);
    REFDATA_READ_FLOAT(m_fPD_U);
    REFDATA_READ_FLOAT(m_fPDInc);
    REFDATA_READ_LONG(m_dwER_L, DWORD);
    REFDATA_READ_LONG(m_dwER_U, DWORD);
    REFDATA_READ_FLOAT(m_fERInc);
    REFDATA_READ_FLOAT(m_fPAR_L);
    REFDATA_READ_FLOAT(m_fPAR_U);
    REFDATA_READ_FLOAT(m_fPARInc);
    REFDATA_READ_LONG(m_dwBR_L, DWORD);
    REFDATA_READ_LONG(m_dwBR_U, DWORD);
    REFDATA_READ_FLOAT(m_fMD_L);
    REFDATA_READ_FLOAT(m_fMD_U);
    REFDATA_READ_FLOAT(m_fMDInc);
    REFDATA_READ_FLOAT(m_fMAR_L);
    REFDATA_READ_FLOAT(m_fMAR_U);
    REFDATA_READ_FLOAT(m_fMARInc);
    REFDATA_READ_FLOAT(m_fPDStr_L);
    REFDATA_READ_FLOAT(m_fPDStr_U);
    REFDATA_READ_FLOAT(m_fMDInt_L);
    REFDATA_READ_FLOAT(m_fMDInt_U);
    REFDATA_READ_LONG(m_dwQuivered, DWORD);
    REFDATA_READ_LONG(m_adwAmmo_TID4[0], DWORD);
    REFDATA_READ_LONG(m_adwAmmo_TID4[1], DWORD);
    REFDATA_READ_LONG(m_adwAmmo_TID4[2], DWORD);
    REFDATA_READ_LONG(m_adwAmmo_TID4[3], DWORD);
    REFDATA_READ_LONG(m_adwAmmo_TID4[4], DWORD);
    REFDATA_READ_LONG(m_dwSpeedClass, DWORD);
    REFDATA_READ_LONG(m_dwTwoHanded, DWORD);
    REFDATA_READ_LONG(m_dwRange, DWORD);
    REFDATA_READ_LONG(m_dwPAttackMin_L, DWORD);
    REFDATA_READ_LONG(m_dwPAttackMin_U, DWORD);
    REFDATA_READ_LONG(m_dwPAttackMax_L, DWORD);
    REFDATA_READ_LONG(m_dwPAttackMax_U, DWORD);
    REFDATA_READ_FLOAT(m_fPAttackInc);
    REFDATA_READ_LONG(m_dwMAttackMin_L, DWORD);
    REFDATA_READ_LONG(m_dwMAttackMin_U, DWORD);
    REFDATA_READ_LONG(m_dwMAttackMax_L, DWORD);
    REFDATA_READ_LONG(m_dwMAttackMax_U, DWORD);
    REFDATA_READ_FLOAT(m_fMAttackInc);
    REFDATA_READ_FLOAT(m_fPAStrMin_L);
    REFDATA_READ_FLOAT(m_fPAStrMin_U);
    REFDATA_READ_FLOAT(m_fPAStrMax_L);
    REFDATA_READ_FLOAT(m_fPAStrMax_U);
    REFDATA_READ_FLOAT(m_fMAInt_Min_L);
    REFDATA_READ_FLOAT(m_fMAInt_Min_U);
    REFDATA_READ_FLOAT(m_fMAInt_Max_L);
    REFDATA_READ_FLOAT(m_fMAInt_Max_U);
    REFDATA_READ_LONG(m_dwHR_L, DWORD);
    REFDATA_READ_LONG(m_dwHR_U, DWORD);
    REFDATA_READ_FLOAT(m_fHRInc);
    REFDATA_READ_LONG(m_dwCHR_L, DWORD);
    REFDATA_READ_LONG(m_dwCHR_U, DWORD);
    for (int i = 0; i < 20; ++i)
    {
        REFDATA_READ_LONG(m_adwParam[i], DWORD);
        REFDATA_READ_STRING(m_astrDesc128[i]);
    }
    REFDATA_READ_LONG(m_byMaxMagicOptCount, BYTE);
    m_byChildItemCount = (BYTE)parser.ReadLong(bFound);
    return bFound;
}
