#include "SR_GameServer/SocketOptionOP.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObjChar.h"             // BindingOptionOP_New3
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf

// SocketOptionOP.cpp: CSocketOptionOP (0x66E150 .. 0x66EAA0). The other slots come with
// chunks 74 and 107.

// The pool's dynamic initializer (sub_66E300; the AUTO pass took it for an STL instance).
CChunkAllocatorST<CSocketOptionOP> CSocketOptionOP::s_Pool(NULL, 0, 500, "CSocketOptionOP");

// sub_66E150 (__cdecl): a block of the pool, marked in use.
IBindingOptionOP* BindingOptionOP_New3()
{
    CSocketOptionOP* pOP = CSocketOptionOP::s_Pool.Alloc();
    pOP->m_bInUse = 1;
    return pOP;
}

// sub_66E1E0 (CAlchemyMagicOptionOP::AddBindingOption is folded into this code)
BYTE CSocketOptionOP::AddBindingOption(DWORD /*dwArg1*/, DWORD /*dwArg2*/)
{
    LogPrintf(0x2000001, "## Illegal ## CSocketOptionOP::AddBindingOption Entered!");
    BSAssertFail();
    return 0;
}

// The folded copy at sub_66B220 (CAlchemyMagicOptionOP's address).
BYTE CSocketOptionOP::RemoveBindingOption(DWORD /*dwArg1*/, DWORD /*dwArg2*/, DWORD /*dwArg3*/)
{
    LogPrintf(0x2000001, "## Illegal ## CSocketOptionOP::RemoveBindingOption Entered!");
    BSAssertFail();
    return 0;
}
