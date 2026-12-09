#include "SR_GameServer/UsedQuestLimit.h"

// ---------------------------------------------------------------------------------------------
// CUsedQuestLimit (chunk 87)

// CUsedQuestLimit::ctor (0x6543D0, __stdcall): the base, then m_dw0C 0.
CUsedQuestLimit::CUsedQuestLimit()
{
    m_dw0C = 0;
}

// sub_654450 (the vector deleting slot 0 0x654430): the base's destructor only.
CUsedQuestLimit::~CUsedQuestLimit()
{
}

// CUsedQuestLimit::vf07: nothing is used; 1.
WORD CUsedQuestLimit::Use(CMsg* /*pMsg*/)
{
    return 1;
}
