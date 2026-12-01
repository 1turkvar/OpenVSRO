#include "CEFMesh.h"

// CRT free thunk used by the original destructor (j_j__free at 0xB4388E).
extern "C" void j_j__free(void* block);

// 0xCAF680
CEFMesh::CEFMesh()
{
    // vptr is installed by the compiler; the original then zeroes both buffer pointers and counts.
    m_pBuffer04 = 0;
    m_pBuffer0C = 0;
    m_count08 = 0;
    m_count10 = 0;
}

// 0xCAF6A0
CEFMesh::~CEFMesh()
{
    // The original resets the vftable first, then frees each buffer if non-null. Order preserved:
    // +0x04 buffer, then +0x0C buffer.
    if (m_pBuffer04)
        j_j__free(m_pBuffer04);
    if (m_pBuffer0C)
        j_j__free(m_pBuffer0C);
}
