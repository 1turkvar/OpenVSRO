#pragma once

#include "Launcher/LauncherStl.h"

// Owner of memory blocks (vftable 0x49454c, 0x10 bytes). The launcher has one global instance
// and never adds a block to it.
class CMemBufManager
{
public:
    // 0x43ef50
    CMemBufManager()
    {
    }
    // 0x43f0f0 (deleting 0x43f160): Clear.
    virtual ~CMemBufManager();                                              // 0

    // 0x43f080: frees every block.
    void Clear();

public:
    LList<void*>::Type  m_listBuffers;      // +4
};

C_ASSERT(sizeof(CMemBufManager) == 0x10);

// 0x4b9004 (dynamic initialiser 0x490c90, destruction 0x491260)
extern CMemBufManager g_MemBufManager;
