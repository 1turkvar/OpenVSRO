#include "CEEProgramBase.h"

// 0xCA19E0
CEEProgramBase::CEEProgramBase(const SEEProgramSource* source)
{
    // The vptr install is compiler-emitted. The two fields mirror the original stores at
    // 0xCA19EC (this+0x04 = source->+0x08) and 0xCA19F2 (this+0x08 = source).
    m_context = source->contextAt08;
    m_source  = source;
}

// 0xCA1A00 (vftable slot 0)
CEEProgramBase::~CEEProgramBase()
{
    // Reinstall the vptr only (compiler-emitted); no field teardown in the original.
}

// 0xCA1A10 (vftable slot 1)
void CEEProgramBase::OnReserved()
{
    // nullsub: empty body, no observable effect.
}
