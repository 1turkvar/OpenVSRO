#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/BSDebug.h"

// RefClassFactory.h: CRefClassFactory<T> (RTTI CRefClassFactory<AI::CAIMsg, ...>, vftable
// 0xAF96A4, 0x7C bytes), the factory of the reference counted AI messages of CGameAI (+9C).
// Provided by GS51: only what GS50 calls is declared; the layout is opaque.

template <class T>
class CRefClassFactory
{
public:
    // sub_54D9E0 (__stdcall)
    CRefClassFactory();
    // CRefClassFactory_CAIMsg_AI_AI::dtor (deleting vf00 0x54E6C0)
    virtual ~CRefClassFactory();                                                // 0

    // sub_54F0A0 (factory; count pushed): nCount objects; FALSE on a failure.
    BOOL Initialize(DWORD nCount);
    // sub_54DAF0 (factory): a free object (one reference), NULL when there is none.
    T* Alloc();
    // sub_54CB30 (factory; object pushed): the object is free again.
    void Free(T* pObj);
    // Inlined by CGameAI::Release (0x54AF40): the tree +60 and the list +6C are emptied,
    // sub_54F2A0 runs on +04 and +78 becomes 0.
    void Clear();

public:
    BYTE            m_ab04[0x7C - 0x04];    // +04
};
