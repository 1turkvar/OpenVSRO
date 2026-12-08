#pragma once

#include <windows.h>
#include <string>
#include <vector>

class CRefDataParser;

// A MagicOption row, _RefMagicOpt (RTTI RefMagicOption, vftable 0x100A78F4, 1 slot: Parse;
// 0x208 bytes).
class RefMagicOption
{
public:
    // 0x1002A8E0
    RefMagicOption();

    // 0x10027AE0: the columns, then empties the two lists.
    virtual bool Parse(CRefDataParser& parser);

    DWORD GetRefDataKey() const { return m_dwID; }

public:
    BYTE                m_byService;                // +4
    DWORD               m_dwID;                     // +8
    std::string         m_strMOptName128;           // +C
    std::string         m_strAttrType;              // +28
    DWORD               m_dwMLevel;                 // +44
    float               m_fProb;                    // +48
    DWORD               m_dwWeight;                 // +4C
    DWORD               m_adwParam[16];             // +50
    DWORD               m_adwExcFunc[6];            // +90
    std::string         m_astrAvailItemGroup[10];   // +A8
    DWORD               m_adwReqClass[10];          // +1C0
    std::vector<DWORD>  m_vecList1;                 // +1E8 emptied by Parse, never filled
    std::vector<DWORD>  m_vecList2;                 // +1F8 emptied by Parse, never filled
};

C_ASSERT(FIELD_OFFSET(RefMagicOption, m_dwID) == 0x8);
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_strAttrType) == 0x28);
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_dwMLevel) == 0x44);
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_adwParam) == 0x50);
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_adwExcFunc) == 0x90);
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_astrAvailItemGroup) == 0xA8);
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_adwReqClass) == 0x1C0);
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_vecList1) == 0x1E8);
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_vecList2) == 0x1F8);
C_ASSERT(sizeof(RefMagicOption) == 0x208);
