#include "CEffectParticle.h"
#include <string.h>

// Deferred callees from other batches. sub_C80EF0 takes the receiver in ECX (recovered from the dtor's
// call-site asm), so it is a __thiscall function pointer. sub_402AE0 is the sized pooled free.
extern void  (__thiscall* sub_C80EF0)(CEffectParticle* self);        // 0x0C80EF0 - foreign referenced-object cleanup
extern void* sub_402AE0(void* block, unsigned int bytes);            // 0x0402AE0 CPoolAlloc::Deallocate (sized free)

// 0x0C815B0: the original zero-fills the transform and sets it to identity, initialises the scalar
// state and the inline name, then redundantly zero-fills and re-identities the transform a second time.
// Both passes are preserved verbatim for byte-exactness.
CEffectParticle::CEffectParticle()
{
    memset(m_transform, 0, 0x40u);
    m_transform[15] = 1.0f;
    m_transform[10] = 1.0f;
    m_transform[5]  = 1.0f;
    m_transform[0]  = 1.0f;

    m_name.cap = 15;
    m_name.len = 0;
    m_name.buf[0] = 0;

    m_field5C = 0;
    m_field54 = 0;
    m_field50 = 0;
    m_fieldAC = 0;
    m_fieldB0 = 0;
    m_fieldCC = 0;
    m_fieldB4 = 0;
    m_flag4C = 0;
    m_flag08 = 0;

    memset(m_transform, 0, 0x40u);
    m_transform[15] = 1.0f;
    m_transform[10] = 1.0f;
    m_transform[5]  = 1.0f;
    m_transform[0]  = 1.0f;

    m_fieldB8 = 0;
    m_fieldBC = 0;
    m_fieldC4 = 0;
    m_fieldC8 = 0;
}

// 0x0C81530: reinstall the vptr, release the referenced foreign object, free the name's heap buffer if
// it is in large-string mode, then reset the name to the empty small-string state.
CEffectParticle::~CEffectParticle()
{
    sub_C80EF0(this);

    if ( m_name.cap >= 0x10 )
        sub_402AE0(m_name.ptr, m_name.cap + 1);

    m_name.cap = 15;
    m_name.len = 0;
    m_name.buf[0] = 0;
}
