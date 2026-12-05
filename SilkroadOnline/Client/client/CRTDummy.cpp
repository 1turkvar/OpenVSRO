#include "client/CRTDummy.h"

// STransform7::Compose 0xC48D50 (cdecl): out.trans = RotateByQuat(parent.quat, local.trans) + parent.trans
// (0xC48770); out.quat = parent.quat * local.quat (0xC48A40). Unresolved extern in the FAST client_lib;
// resolves when its own object is ported.
extern void Transform7_Compose(STransform7* pOut, const STransform7* pParent, const STransform7* pLocal);

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// Inlined into the pool allocator 0xC51E80.
CRTDummy::CRTDummy()
{
    // CRTSocket() has run; a dummy only needs its kind. m_bracketName stays as the recycled pool byte.
    m_kind = 2;
}

// slot 0 (0xC51E10): base CRTSocket teardown + compiler-emitted scalar deleting thunk.
CRTDummy::~CRTDummy()
{
}

// ------------------------------------------------------------------------------------------------
// Socket slots
// ------------------------------------------------------------------------------------------------

// slot 2 (0xC51DC0): a dummy never blends.
void CRTDummy::BlendTransform(float /*weight*/, const STransform7* /*pTransform*/)
{
}

// slot 3 (0xC4BBB0)
void CRTDummy::UpdateTransformRecursive(char bOnlyDirty)
{
    if (!bOnlyDirty || (m_flags & 1))
    {
        // BUG(CL-1006): m_pParent is dereferenced without a null check.
        // World transform (m_transformB) = parent world transform composed with this dummy's local
        // transform (m_transformA).
        Transform7_Compose(&m_transformB, &m_pParent->m_transformB, &m_transformA);

        for (LList<CRTSocket*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it)
            (*it)->UpdateTransformRecursive(bOnlyDirty);   // virtual slot 3 (CRTBone or CRTDummy child)
    }
}

// slot 4 (0xC51DD0): no-op.
void CRTDummy::ResetBlend(char /*bOnlyDirty*/)
{
}

// slot 5 (0xC51DE0): no-op.
void CRTDummy::FlushBlend(char /*bOnlyDirty*/)
{
}

// slot 6 (0xC51DF0): no-op -- a dummy's pose matrices stay as set.
void CRTDummy::UpdateTransform()
{
}

CMemPool<0x5330303035340000ui64, CRTDummy, 1000, 1> g_runtimeDummyPool;   // 0x11144C0
