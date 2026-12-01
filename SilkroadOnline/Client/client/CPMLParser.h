#pragma once

#include <windows.h>
#include <stddef.h>

// CPMLParser (RTTI .?AVCPMLParser@@, vftable 0x00DE1A64, 1 slot = scalar deleting destructor
// 0x9B38F0). Polymorphic root, no base. Object size 0x20. It owns two intrusive list control
// blocks (+0x04 and +0x10), each a self-linked sentinel plus a count; the sentinels are created by
// list-factory helpers in the constructor and freed (12-byte pool blocks) in the destructor. The
// list element type is not needed here (only the sentinels and the clear helpers are touched), so
// it is not modelled. The dword at +0x1C is zero-initialised.
struct SPMLListCtrl
{
    DWORD  header;     // +0x00 of the block; set by the factory helper
    void*  sentinel;   // +0x04 of the block; the self-linked list sentinel node (12 bytes)
    DWORD  count;      // +0x08 of the block; element count
};

class CPMLParser
{
public:
    // 0x9B3A30: install the vftable, create both list sentinels, zero both counts and +0x1C. The
    // original wraps this in exception-cleanup EH that releases the first sentinel if the second
    // factory throws.
    CPMLParser();
    // 0x9B2D60: reset the vftable, clear both lists and free both sentinels.
    virtual ~CPMLParser();

public:
    SPMLListCtrl m_list1;     // +0x04
    SPMLListCtrl m_list2;     // +0x10
    DWORD        m_dword1C;   // +0x1C
};

C_ASSERT(sizeof(CPMLParser) == 0x20);
C_ASSERT(offsetof(CPMLParser, m_list1)   == 0x04);
C_ASSERT(offsetof(CPMLParser, m_list2)   == 0x10);
C_ASSERT(offsetof(CPMLParser, m_dword1C) == 0x1C);
