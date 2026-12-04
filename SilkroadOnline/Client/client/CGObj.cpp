#include "CGObj.h"
#include "SGWndRuntimeClass.h"

// The CGObj runtime-class record (registered at 0xD78FCD with the factories 0xBA9930 / 0xBA99A0, which
// are not ported yet, so the record is not defined here yet).
extern SGWndRuntimeClass g_CGObjRuntimeClass;   // 0x0110FA90

// 0xBA9900
CGObj::CGObj()
{
    // CObjChild::CObjChild runs first (base subobject ctor), then the compiler installs the CGObj
    // vftable; no CGObj field is initialized. Matches: call base ctor at ECX, store vptr, return this.
}

// 0xBA9920 (scalar deleting destructor 0xBA99C0)
CGObj::~CGObj()
{
    // Installs the CGObj vptr (compiler dtor prologue), then the base CObjChild::~CObjChild runs as
    // the base subobject dtor. No CGObj-specific cleanup. The scalar deleting thunk the compiler emits
    // for slot 2 performs operator delete (-> MemCacheFree 0xB96130), freeing this when flags bit 0 is
    // set, and returns the original this.
}

// 0x629F60
void* CGObj::GetClassMetadataAddress()
{
    return &g_CGObjRuntimeClass;
}

// 0x629F70
int CGObj::GetClassMetadataValue()
{
    return (int)g_CGObjRuntimeClass.pParent;
}
