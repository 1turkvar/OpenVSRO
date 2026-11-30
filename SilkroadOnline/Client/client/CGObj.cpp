#include "CGObj.h"

// Globals read by the metadata overrides. Their real type, owner and initialization are unresolved
// (G35): GetClassMetadataAddress returns the address 0x0110FA90 itself (a pointer value, not a load);
// GetClassMetadataValue reads the dword at 0x0110FA9C (0x0C past the first). The two are not proven to
// be one record. They are declared extern so CGObj asserts no false ownership; the defining batch
// supplies the storage. In a static-library build these stay as external references.
extern BYTE  g_meta_110FA90;    // 0x0110FA90
extern DWORD g_meta_110FA9C;    // 0x0110FA9C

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
    return &g_meta_110FA90;
}

// 0x629F70
int CGObj::GetClassMetadataValue()
{
    return (int)g_meta_110FA9C;
}
