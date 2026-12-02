#include "CGhachaItemSetData.h"

// 0x7444B0
CGhachaItemSetData::CGhachaItemSetData()
{
    // m_vecStrings default-constructs first (member init): the VC8 std::vector ctor sets first/last/end
    // at +0x34/+0x38/+0x3C and deliberately leaves the proxy word at +0x30 untouched - byte-identical
    // to the original, which also zeroes only field34/38/3C. The scalar fields follow.
    m_state04 = 0;
    m_result05 = 0;
    m_token08 = 0;
    m_word0C = 0;
    m_dword10 = 0;
    m_dword14 = 0;
}

// 0x743930
CGhachaItemSetData::~CGhachaItemSetData()
{
    // The vftable reset and the m_vecStrings member dtor are compiler-emitted. The member dtor is the
    // original's 0x4EAB10 teardown: destroy each LWString (0x4E9FC0) and pool-free the element buffer.
}
