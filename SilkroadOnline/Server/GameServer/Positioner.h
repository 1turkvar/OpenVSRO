#pragma once

#include <windows.h>

// Provided by GS52: CPositioner (vftable CPositioner::vftable, 0x28 bytes; deleting destructor
// CPositioner::scalar_deleting_dtor 0x555300). The places around an object: a count and 8
// slots. Only what the COS manager of a player uses (it is the member +0x04 of
// CGObjPC_COSManager) is declared here; the owning part replaces this header.
class CPositioner
{
public:
    // sub_5552E0 (positioner in eax): the count, then the slots (sub_555480).
    CPositioner()
    {
        m_nCount = 0;
        ClearSlots();
    }
    // sub_555320
    virtual ~CPositioner();

    // sub_555330 (positioner in eax; sub_4F9DC0): the slots (sub_555480), then the count.
    void Reset()
    {
        ClearSlots();
        m_nCount = 0;
    }

    // sub_555480 (positioner in eax)
    void ClearSlots()
    {
        for (int i = 0; i < 8; ++i)
            m_apSlot[i] = NULL;
    }

public:
    int     m_nCount;       // +04 the used slots
    void*   m_apSlot[8];    // +08
};

C_ASSERT(FIELD_OFFSET(CPositioner, m_nCount) == 0x04);
C_ASSERT(FIELD_OFFSET(CPositioner, m_apSlot) == 0x08);
C_ASSERT(sizeof(CPositioner) == 0x28);
