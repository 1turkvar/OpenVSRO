#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SNPCWindowView: a view of the unported NPC talk window (control 30, CGInterface::m_pWnd30; the
// index's CIF_NPCWindow). Only the field the interface reads is named; no sizeof claim.
struct SNPCWindowView
{
    BYTE  reserved_000[0x7C4];   // +0x000 .. +0x7C3 the window (CIFMainFrame base and own members)
    DWORD dwTalkTargetId;        // +0x7C4 the object the window talks with (inline 0x704080)
};

C_ASSERT(offsetof(SNPCWindowView, dwTalkTargetId) == 0x7C4);
