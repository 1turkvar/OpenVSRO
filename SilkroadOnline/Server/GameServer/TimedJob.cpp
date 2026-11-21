#include "GameServer/TimedJob.h"

// sub_650930: the float first, then the vftable and the other fields.
CTimedJob::CTimedJob()
{
    m_f0C = 0.0f;
    m_pOwner = NULL;
    m_pRecord = NULL;
    m_dw10 = 0;
}
