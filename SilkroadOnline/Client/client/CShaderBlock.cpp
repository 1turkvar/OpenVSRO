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
