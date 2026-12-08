#include "RefObjChar.h"
#include "RefDataRead.h"

// 0x100267B0
bool RefObjChar::Parse(CRefDataParser& parser)
{
    bool bFound = false;
    if (!RefObjCommon::Parse(parser))
        return false;
    REFDATA_READ_LONG(m_dwLvl, DWORD);
    REFDATA_READ_LONG(m_dwCharGender, DWORD);
    REFDATA_READ_LONG(m_dwMaxHP, DWORD);
    REFDATA_READ_LONG(m_dwMaxMP, DWORD);
    REFDATA_READ_LONG(m_byInventorySize, BYTE);
    m_CanStore.CashItem = 0;
    m_CanStore.Bionic = 0;
    REFDATA_READ_LONG(m_CanStore.TID1, WORD);
    REFDATA_READ_LONG(m_CanStore.TID2, WORD);
    REFDATA_READ_LONG(m_CanStore.TID3, WORD);
    REFDATA_READ_LONG(m_CanStore.TID4, WORD);
    REFDATA_READ_LONG(m_byCanBeVehicle, BYTE);
    REFDATA_READ_LONG(m_byCanControl, BYTE);
    REFDATA_READ_LONG(m_byDamagePortion, BYTE);
    REFDATA_READ_LONG(m_wMaxPassenger, WORD);
    REFDATA_READ_LONG(m_dwAssocTactics, DWORD);
    REFDATA_READ_LONG(m_dwPD, DWORD);
    REFDATA_READ_LONG(m_dwMD, DWORD);
    REFDATA_READ_LONG(m_dwPAR, DWORD);
    REFDATA_READ_LONG(m_dwMAR, DWORD);
    REFDATA_READ_LONG(m_dwER, DWORD);
    REFDATA_READ_LONG(m_dwBR, DWORD);
    REFDATA_READ_LONG(m_dwHR, DWORD);
    REFDATA_READ_LONG(m_dwCHR, DWORD);
    REFDATA_READ_LONG(m_dwExpToGive, DWORD);
    REFDATA_READ_LONG(m_dwCreepType, DWORD);
    REFDATA_READ_LONG(m_dwKnockdown, DWORD);
    REFDATA_READ_LONG(m_dwKO_RecoverTime, DWORD);
    for (int i = 0; i < 10; ++i)
    {
        REFDATA_READ_LONG(m_adwDefaultSkill[i], DWORD);
    }
    REFDATA_READ_LONG(m_byTextureType, BYTE);
    for (int i = 0; i < 10; ++i)
    {
        REFDATA_SKIP_LONG();    // Except_N
    }
    return true;
}
