#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList

// SControlerView: a typed view of the input controller CControler (RTTI .?AVCControler@@, base
// CObjChild, sizeof 0x25C; unported). The main frame creates the only instance (g_pControler,
// 0x0110F7D4) in its constructor and deletes it in its destructor; the window procedure queues every
// input message on it and CGFXMainFrame::ProcessInputEvents drains the queue once per frame. Only the
// members the main frame uses are named; the rest stays reserved until CControler is ported (layout
// from its constructor 0xBA6960 / destructor 0xBA6880 / PollEvent 0xBA7240).
struct SControlerView
{
    struct Vtbl
    {
        void* reserved_00_01[2];                                                     // slots 0..1
        // slot 2 (+0x08): scalar deleting destructor. The main frame passes 0 (destroy only) and frees
        // the block itself.
        void* (__thiscall* ScalarDeletingDestructor)(SControlerView* pThis, unsigned int nFlags);
    };

    // The queue length read under the queue lock (inlined by the main frame's input pump).
    bool HasQueuedEvents()
    {
        EnterCriticalSection(&m_csEventQueue);
        bool bQueued = m_eventQueue.size() != 0;
        LeaveCriticalSection(&m_csEventQueue);
        return bQueued;
    }

    const Vtbl*       vfptr;               // +0x000
    BYTE              reserved_004[0x28];  // +0x004 .. +0x02B (CObjChild timer part, cursor state)
    CRITICAL_SECTION  m_csEventQueue;      // +0x02C guards m_eventQueue
    LList<MSG>::Type  m_eventQueue;        // +0x044 queued window input messages (36-byte nodes)
    int               m_nMouseX;           // +0x050 last WM_MOUSEMOVE position
    int               m_nMouseY;           // +0x054
    BYTE              reserved_058[0x204]; // +0x058 .. +0x25B (key state tables, mouse buttons)
};

C_ASSERT(sizeof(SControlerView) == 0x25C);
C_ASSERT(offsetof(SControlerView, m_csEventQueue) == 0x02C);
C_ASSERT(offsetof(SControlerView, m_eventQueue)   == 0x044);
C_ASSERT(offsetof(SControlerView, m_nMouseX)      == 0x050);
C_ASSERT(offsetof(SControlerView, m_nMouseY)      == 0x054);
