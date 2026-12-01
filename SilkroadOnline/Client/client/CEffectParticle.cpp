#include "CEffectParticle.h"
#include "BSLib/PoolAlloc.h"   // CPoolAlloc<false>::Deallocate (the unlocked pool, 0x402AE0)
#include <string.h>

// ReleaseOwnedObject takes the receiver in ECX (recovered from the dtor's call-site asm), so it is a
// __thiscall function pointer. Its owning class is unresolved in the index ('?'), so it stays an opaque
// typed extern that resolves when its owner is ported.
extern void  (__thiscall* ReleaseOwnedObject)(CEffectParticle* self);   // 0x0C80EF0 owner '?' - release the referenced foreign object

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
    ReleaseOwnedObject(this);

    if ( m_name.cap >= 0x10 )
        CPoolAlloc<false>::Deallocate(m_name.ptr, m_name.cap + 1);

    m_name.cap = 15;
    m_name.len = 0;
    m_name.buf[0] = 0;
}
