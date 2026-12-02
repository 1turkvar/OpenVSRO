#include "CQuestData.h"

// 0x97E870
CQuestData::CQuestData()
{
    // The six LWString members and m_list default-construct first (member init) - that is the
    // original's sub_97E7B0 helper, the compiler's inlined empty-string / list-head setup. The ctor
    // body then only sets the two byte defaults below (m_dwId, m_byFlagA and the pad bytes are left
    // uninitialized, exactly as in the binary; the loaders always write them).
    m_byFlagB = 0xFF;
    m_byFlagC = 0;
}

// 0x97E780
CQuestData::~CQuestData()
{
    // The vftable reset and the member teardown (original sub_97E660: list clear + pool-free the head
    // node, then the six LWString dtors in reverse order) are compiler-emitted from the member set.
}
