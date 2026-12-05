#include "CShaderBlock.h"

#include <stdlib.h>   // free (the parameter values are raw operator-new'd C strings)

// 0xC59570
CShaderBlock::CShaderBlock()
{
    // vptr install is compiler-emitted; m_params and m_str default-construct empty.
}

// 0xC593A0 (slot 0)
CShaderBlock::~CShaderBlock()
{
    Clear();
    // m_params and m_str then tear themselves down (pool-free their nodes/buffer).
}

// 0xC57A00
void CShaderBlock::Clear()
{
    for ( ParamMap::iterator it = m_params.begin(); it != m_params.end(); ++it )
        free(it->second);     // the value string was allocated with operator new (a malloc wrapper)
    m_params.clear();
    m_str.clear();
}

// 0xC56F40
const char* CShaderBlock::FindParameter(const LString& name)
{
    ParamMap::iterator it = m_params.find(name);
    if ( it == m_params.end() )
        return 0;
    return it->second;
}

// 0xC58010
BOOL CShaderBlock::ExtractSectionByName(const LString* pName, LString* pOut)
{
    pOut->clear();
    if (pName->size() == 0)
        return FALSE;

    LString strMarker("##", 2);
    strMarker.append(*pName, 0, LString::npos);

    int nMarker = (int)m_str.find(strMarker.c_str(), 0, strMarker.size());
    if (nMarker < 0)
        return FALSE;

    int nOpen = (int)m_str.find("{", nMarker, 1);
    if (nOpen < 0)
        return FALSE;
    int nClose = (int)m_str.find("}", nOpen, 1);
    if (nClose < 0)
        return FALSE;

    LString strSection = m_str.substr(nOpen + 1, nClose - nOpen - 1);
    return ResolveDefines(&strSection, pOut);
}
