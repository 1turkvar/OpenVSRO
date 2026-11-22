#include "SR_GameServer/GObjCOS_Cart.h"

#include "SR_GameServer/GObjFactory.h"
#include "SR_GameServer/GObjPoolT.h"

BS_IMPLEMENT_RUNTIME_CLASS(CGObjCOS_Cart, NULL, NULL, &CGObjCOS::classCGObjCOS)

// The pool of the carts (the dynamic initializer sub_4D3180, exit function sub_4D3250; PopFree
// sub_4D3580, AllocItemBlock sub_4D3A10, Free sub_4D3310).
CChunkAllocatorST<CGObjCOS_Cart> CGObjCOS_Cart::s_Pool(NULL, 0, 500, "CGObjCOS_Cart");

// sub_4D2DF0 (GObjFactory_NewObject, TypeID 1-2-3, the cart)
CGObj* GObjPool_New1_2_3_2()
{
    return GObjPool_New(CGObjCOS_Cart::s_Pool);
}

CGObjCOS_Cart::CGObjCOS_Cart()
{
}

CGObjCOS_Cart::~CGObjCOS_Cart()
{
}

// sub_4D95C0 (also CGObjCOS_Summoned::Reset, GObjCOS_Summoned.cpp)
void CGObjCOS_Cart::Reset()
{
    CGObjCOS::Reset();
}

void CGObjCOS_Cart::FreeToPool(CGObj** ppObj)
{
    GObjPool_Delete(s_Pool, ppObj, "CGObjCOS_Cart");
}

void CGObjCOS_Cart::Release()
{
    CGObjCOS::Release();
}
