#include "CWorldMapGuideDataManager.h"

// 0x96FBB0
CWorldMapGuideDataManager::CWorldMapGuideDataManager()
{
    // Only the vptr and guideName are set up: guideName is default-constructed empty by its implicit
    // member initializer (res=7, size=0, buf[0]=0 -- the inlined LWString default ctor the original
    // shows). field04..field20 are deliberately left UNINITIALISED to match the original ctor, which
    // writes nothing to them; the foreign reader 0x96FBF0 fills them afterwards. (Quirk preserved.)
}

// 0x96FB10
CWorldMapGuideDataManager::~CWorldMapGuideDataManager()
{
    // Empty: ~LWString runs implicitly after this and does the whole teardown the original inlines
    // (if res >= 8, CPoolAlloc::Deallocate(buf, 2*res+2); then res=7, size=0, buf[0]=0). The scalar
    // deleting dtor (0x96FBD0, slot 0) then does the plain global free(this) -- this record uses the
    // global operator new/delete, not a pool, so there is nothing else to release here.
}
