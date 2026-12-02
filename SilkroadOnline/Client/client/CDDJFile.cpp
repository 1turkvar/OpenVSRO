#include "CDDJFile.h"

// Release a foreign polymorphic object through its vtable slot 2 (byte offset +8), passing the object
// pointer. The original calls `(*(obj->vtbl + 2))(obj)`; the exact interface type is unresolved.
static void ReleaseForeign(SDDJReleasable* obj)
{
    typedef void(__stdcall* FnRelease)(SDDJReleasable*);
    ((FnRelease)obj->vtbl[2])(obj);
}

// Shared field initialization used by both constructors: the fixed scalars and the 'DXT1' format tag.
// m_name is already default-constructed empty. The two config fields are written by the caller, then
// InitializeResourceState.
static void InitFixedFields(CDDJFile* self)
{
    self->m_dw28   = 0;
    self->m_dw2C   = 0;
    self->m_dw30   = 0;
    self->m_dw34   = 1;
    self->m_format = 0x31545844;   // 'DXT1'
    self->m_dw3C   = 3;
    self->m_dw40   = 4;
}

// 0x00B8C8E0
CDDJFile::CDDJFile()
{
    InitFixedFields(this);
    m_config24 = 0;
    m_config20 = 0;
    InitializeResourceState();
}

// 0x00B8C990
CDDJFile::CDDJFile(int configFirst, int configSecond)
{
    InitFixedFields(this);
    m_config24 = configFirst;    // +0x24 holds the first stack argument
    m_config20 = configSecond;   // +0x20 holds the second stack argument
    InitializeResourceState();
}

// 0x00B8D600
int CDDJFile::InitializeResourceState()
{
    m_pResource48 = 0;           // +0x48 releasable pointer
    m_pResource4C = 0;           // +0x4C releasable pointer
    m_dw44        = 0;           // +0x44 scalar
    return 0;
}

// 0x00B8EAD0 (scalar deleting destructor 0x00B8C970)
CDDJFile::~CDDJFile()
{
    // The vftable reinstall at entry is the compiler-emitted vptr reset. Release the two foreign
    // objects (each through vtable slot 2); the name string's heap is freed by its implicit destructor
    // after this body. EAX in the original is the sized-dealloc residue.
    if ( m_pResource48 )
    {
        ReleaseForeign(m_pResource48);
        m_pResource48 = 0;
    }
    if ( m_pResource4C )
    {
        ReleaseForeign(m_pResource4C);
        m_pResource4C = 0;
    }
}
