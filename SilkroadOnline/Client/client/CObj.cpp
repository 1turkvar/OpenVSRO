#include "CObj.h"

// Class-metadata globals read by the metadata accessors. Their real type, owner and meaning are
// unresolved (G19): 0x0110F908 sits 0x0C after 0x0110F8FC, but the two are not proven to be a single
// record. They are declared here as externs so CObj asserts no false ownership of them; their defining
// batch supplies the storage. In a static-library build these stay as external references.
extern BYTE  g_objMetaRecord_110F8FC;   // 0x0110F8FC  CObj class-metadata record (slot 0 returns &it)
extern DWORD g_objMetaValue_110F908;    // 0x0110F908  CObj class-metadata value  (slot 1 returns it)

// 0xB92870
CObj::CObj()
{
    // Only the CObj vftable is installed (mov [this], &CObj::`vftable'; return this). No members.
}

// 0x5CD450 (scalar deleting destructor 0x5CD480)
CObj::~CObj()
{
    // Reset the vftable only; no field cleanup and no free. The scalar deleting thunk the compiler
    // emits for vslot 2 performs the operator delete (-> MemCacheFree 0xB96130), freeing this when
    // its flags bit 0 is set, and returns the original this.
}

// 0x5CD460
void* CObj::GetClassMetadataAddress()
{
    return &g_objMetaRecord_110F8FC;
}

// 0x5CD470
int CObj::GetClassMetadataValue()
{
    return (int)g_objMetaValue_110F908;
}
