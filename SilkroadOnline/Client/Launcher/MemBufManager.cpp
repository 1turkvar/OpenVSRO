#include <windows.h>

#include "Launcher/MemBufManager.h"

CMemBufManager g_MemBufManager;

CMemBufManager::~CMemBufManager()
{
    Clear();
}

void CMemBufManager::Clear()
{
    for (LList<void*>::Type::iterator it = m_listBuffers.begin(); it != m_listBuffers.end(); ++it)
        operator delete(*it);
    m_listBuffers.clear();
}
