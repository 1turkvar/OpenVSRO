#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LHashMap
#include "CObjChild.h"

class CMsgStreamBuffer;

// CNetProcessThird (RTTI .?AVCNetProcessThird@@, vftable 0xDDD7D4, 7 slots): the third set of the game
// server's message handlers (item mall stock, the open market, ...). CPSMission::OnCreate (0x84C8D0)
// makes one (MemCacheAlloc 0x50, the constructor 0x8A4820) into CPSMission +0x138; the constructor
// fills its handler table and registers it with the current process, whose DispatchToHandlers offers
// every message to slot 6. Base CObjChild at +0 (CObjChild's slots 0 / 1 / 3 / 4 / 5); overridden: slot 2
// (deleting destructor 0x89C380) and slot 6 (the dispatcher 0x8A1B10).
class CNetProcessThird : public CObjChild
{
public:
    // A message handler (the table value; __thiscall, the message on the stack).
    typedef void (CNetProcessThird::*PFN_PACKET_HANDLER)(CMsgStreamBuffer* pMsg);

    // 0x8A4820: the handler table (RegisterPacketHandlers), the registration with the current process,
    // an empty chunk stream (operator new 0x1C).
    CNetProcessThird();
    // 0x89C2C0 (deleting 0x89C380, slot 2): unregistered from the current process; the chunk stream is
    // deleted.
    virtual ~CNetProcessThird();

    // 0x8A1B10 (slot 6, CObjChild's ReturnZeroForArgument): run the handler of the message's id; 0 when
    // there is none.
    virtual int ReturnZeroForArgument(void* pArg);

    // 0x8A4010: the 62 opcode -> handler entries.
    void RegisterPacketHandlers();

    // --- message handlers (opcode in brackets) ---
    // 0x8A1360 [0xB121]: the item mall stock quantities of a group (package, quantity) -> the new item
    // mall window is refreshed; result 2 carries an error (dropped).
    void OnStockQuantityUpdate(CMsgStreamBuffer* pMsg);

public:
    LHashMap<WORD, PFN_PACKET_HANDLER>::Type m_hashHandlers;  // +0x20 opcode -> handler
    CMsgStreamBuffer* m_pChunkStream;               // +0x48 the multi-message transfers (owned)
    DWORD             m_dw4C;                       // +0x4C (not set by the constructor)

private:
    CNetProcessThird(const CNetProcessThird&);              // not defined
    CNetProcessThird& operator=(const CNetProcessThird&);   // not defined
};

C_ASSERT(offsetof(CNetProcessThird, m_hashHandlers) == 0x20);
C_ASSERT(offsetof(CNetProcessThird, m_pChunkStream) == 0x48);
C_ASSERT(sizeof(CNetProcessThird) == 0x50);
