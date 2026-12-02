#include "CShaderBlockManager.h"

// 0xC595E0
CShaderBlockManager::CShaderBlockManager()
{
    // vptr install is compiler-emitted; m_blocks and m_str default-construct empty.
}

// 0xC594C0 (slot 0)
CShaderBlockManager::~CShaderBlockManager()
{
    Clear();
    // m_blocks and m_str then tear themselves down.
}

// 0xC57AA0
void CShaderBlockManager::Clear()
{
    for ( BlockMap::iterator it = m_blocks.begin(); it != m_blocks.end(); ++it )
    {
        if ( it->second )
            delete it->second;     // CShaderBlock vslot 0 scalar deleting dtor (flag 1 -> free)
    }
    m_blocks.clear();
    m_str.clear();
}
