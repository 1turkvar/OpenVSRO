#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/BSDebug.h"

// InstancePool.h: CInstancePool<T> (RTTI CInstancePool<AI::CTactics, ...>, vftable 0xAF9694,
// 0x24 bytes), the blocks of tactics of CGameAI (+04). Provided by GS51: only what GS50 calls
// is declared; the layout is opaque.

template <class T>
class CInstancePool
{
public:
    // sub_54D4F0 (__stdcall)
    CInstancePool();
    // CInstancePool_CTactics_AI_AI::dtor (deleting vf00 0x54E620)
    virtual ~CInstancePool();                                                   // 0

    // sub_54D5E0 (__stdcall pool): the first block of objects (50000 tactics).
    void Initialize();
    // sub_54D700 (pool): every object is given back.
    void Clear();
    // sub_54D770 (pool in eax; object pushed): the object is free again.
    void Free(T* pObj);

public:
    BYTE            m_ab04[0x24 - 0x04];    // +04
};
