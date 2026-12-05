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

// 0xC59650
CShaderBlock* CShaderBlockManager::GetOrLoadShaderBlock(IFileManager* pFileManager, const LString* pPath)
{
    BlockMap::iterator it = m_blocks.find(*pPath);   // 0xC56DC0
    if (it != m_blocks.end())
        return it->second;

    CShaderBlock* pBlock = new CShaderBlock;   // 0x2C bytes, ctor 0xC59570
    if (!pBlock->LoadBlocksFromFile(pFileManager, pPath))   // 0xC58C70
    {
        delete pBlock;   // slot 0 with the delete flag
        return NULL;
    }
    m_blocks.insert(BlockMap::value_type(*pPath, pBlock));   // 0xC58B00
    return pBlock;
}
