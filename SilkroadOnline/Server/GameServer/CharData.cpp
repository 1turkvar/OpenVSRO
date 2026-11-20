#include "GameServer/CharData.h"

// sub_426690: the members in their order, then the three counters.
CharData::CharData()
{
    m_dw04 = 0;
    m_dw4C = 0;
    m_dw50 = 0;
}

// CharData::dtor (0x426570): the call of slot 2 is direct, as in any destructor.
CharData::~CharData()
{
    CharData::Release();
}

// CharData::vf01 (0x426440)
void CharData::Clear()
{
    m_dw04 = 0;
    m_vec08.clear();
    m_list18.clear();
    m_vec24.clear();
    m_list34.clear();
    m_dw4C = 0;
    m_dw50 = 0;
    m_list40.clear();
    m_list54.clear();
    m_list60.clear();
}

// CharData::vf03 (0x424810)
BOOL CharData::IsEmpty()
{
    return m_dw04 == 0 && m_vec08.empty() && m_list18.empty() && m_list54.empty();
}
