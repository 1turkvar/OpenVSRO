#pragma once
#include "sDataStream.h"

// BUF_CHARACTER_STATUS ('BCS1'): the "[BCS1:NAME,A|P,VALUE,V1,V2,V3,V4,V5]" stream; the five status
// values go into m_vecStatus. RTTI .?AUBUF_CHARACTER_STATUS@@, vftable 0xDD2898. Constructor 0x82ECA0,
// destructor body 0x82ED00 (the vector, then the base string).
struct BUF_CHARACTER_STATUS : public sDataStream
{
public:
    // 0x82ECA0
    BUF_CHARACTER_STATUS()
    {
        m_dw04 = 'BCS1';
    }

    // vftable slot 1, 0x82F740.
    virtual BOOL Parse(const LString& strData, int* pnPos);

    int                  m_nValue;      // +0x28
    LVector<int>::Type   m_vecStatus;   // +0x2C
};

C_ASSERT(offsetof(BUF_CHARACTER_STATUS, m_nValue)    == 0x28);
C_ASSERT(offsetof(BUF_CHARACTER_STATUS, m_vecStatus) == 0x2C);
C_ASSERT(sizeof(BUF_CHARACTER_STATUS) == 0x3C);
