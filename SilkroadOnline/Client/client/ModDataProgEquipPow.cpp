#include "ModDataProgEquipPow.h"

// 0xC5B8F0 (teardown helper; coverage index owner 'free', name still sub_C5B8F0): if the +0x2C pooled
// resource is set, it takes a lock (GetMemberAtOffset28 @0xBC1020, owner '?') and releases the handle
// (ReleaseResourceEntry @0xBEBB20, owner '?'), then clears it. Both callees have owner '?' in the index
// and stay opaque; the helper itself is kept as sub_ + comment and invoked over the whole object.
extern void sub_C5B8F0(void* pModData);

// 0xC03C40 (destructor body; the scalar-deleting thunk is 0xC03CA0): release the owned resource. The
// own-vptr set at entry, the exception frame and the final base vptr reset are compiler-emitted.
ModDataProgEquipPow::~ModDataProgEquipPow()
{
    sub_C5B8F0(this);
}
