#include "sDataStream.h"

// 0x82D860 (vftable-adjacent, thiscall). The original compares the whole token against "A" then "P";
// an equal-length one-character compare, i.e. strText == "A" / == "P".
void sDataStream::SetTagFromText(const LString& strText)
{
    if ( strText == "A" )
        m_nTarget = TARGET_A;
    else if ( strText == "P" )
        m_nTarget = TARGET_P;
    // else: leave m_nTarget unchanged (the client has no assert here).
}
