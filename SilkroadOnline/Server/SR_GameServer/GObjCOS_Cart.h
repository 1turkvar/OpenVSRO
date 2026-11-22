#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/GObjCOS.h"

// GObjCOS_Cart.cpp: the cart of a trader (TypeID 1-2-3, the factory's second COS pool).

// ---------------------------------------------------------------------------------------------
// CGObjCOS_Cart (vftable 0xAF127C, 403 slots; CBase part vftable_4 0xAF18CC): runtime class
// 0xADEB18 ("CGObjCOS_Cart", 0x1CE0 bytes, no factory, base CGObjCOS). Only slots 0, 213 and 214
// differ from CGObjCOS.

class CGObjCOS_Cart : public CGObjCOS
{
    BS_DECLARE_RUNTIME_CLASS(CGObjCOS_Cart)             // CBase slot 0 (0x4D2DE0)

public:
    // CGObjCOS_Cart::ctor (0x4D2E90)
    CGObjCOS_Cart();
    // sub_4D2EF0 (CBase slot 1 0x4D47F0 -> sub_4D3D70, the deleting destructor)
    virtual ~CGObjCOS_Cart();

    // sub_4D95C0 (folded with CGObjCOS_Summoned::Reset): jumps to CGObjCOS::Reset (sub_4D19B0).
    virtual void Reset();                                   // 0
    virtual void FreeToPool(CGObj** ppObj);                 // 213 (0x4D2E30)
    // j_j_CGObjNPC::vf214 (0x4D2F40, folded with CGObjCOS_Summoned's slot 214): CGObjCOS's.
    virtual void Release();                                 // 214

    static CChunkAllocatorST<CGObjCOS_Cart> s_Pool;         // 0xCD3780
};

C_ASSERT(sizeof(CGObjCOS_Cart) == 0x1CE0);
