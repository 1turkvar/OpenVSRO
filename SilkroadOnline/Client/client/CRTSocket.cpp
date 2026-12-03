#include "client/CRTSocket.h"
#include "EngineCommon/AllocPoolAlign16.h"   // CAllocPoolAlign16 (pose / world matrix pools)
#include "EngineCommon/MemPool.h"            // CMemPool (AniState pool)

#include <string.h>   // memset

// --- pools (named; defined by the engine's static pool initialisers) ------------------------------
// 0x11143C0: the 192-byte 16-aligned pose-matrix pool ("S00082"); one pose triple per socket.
extern CAllocPoolAlign16<0x5330303038320000ULL, 192, 1000, 1> g_matrixPool192_11143C0;
// 0x1112F10: the shared 64-byte 16-aligned matrix pool ("S00078") -- also the world matrix pool here.
extern CAllocPoolAlign16<0x5330303037380000ULL, 64, 1000, 1> g_matrixPool64_1112F10;
// 0x1114410: the AniState pool ("S00052").
extern CMemPool<0x5330303035320000ULL, AniState, 1000, 1> g_aniStatePool_1114410;

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xC50920
CRTSocket::CRTSocket()
{
    // The vftable, m_children (empty list) and m_aniStates (empty map) are compiler-constructed here.
    m_pPrimitive = NULL;
    m_pBranch = NULL;
    m_pParent = NULL;
    m_field28 = 0;

    // Three identity-quaternion transforms; the translations are left uninitialised (quirk).
    m_transformA.quat[0] = m_transformA.quat[1] = m_transformA.quat[2] = 0.0f;
    m_transformA.quat[3] = 1.0f;
    m_transformB.quat[0] = m_transformB.quat[1] = m_transformB.quat[2] = 0.0f;
    m_transformB.quat[3] = 1.0f;
    m_transformC.quat[0] = m_transformC.quat[1] = m_transformC.quat[2] = 0.0f;
    m_transformC.quat[3] = 1.0f;

    // quirk: the original does not null-check the pose allocation before writing the three matrices.
    m_pPose = static_cast<D3DXMATRIX*>(g_matrixPool192_11143C0.Alloc());
    for (int i = 0; i < 3; ++i)
    {
        D3DXMATRIX& matrix = m_pPose[i];
        memset(&matrix, 0, sizeof(D3DXMATRIX));
        matrix.m[0][0] = 1.0f;
        matrix.m[1][1] = 1.0f;
        matrix.m[2][2] = 1.0f;
        matrix.m[3][3] = 1.0f;
    }

    m_flags = 0;
    m_scale = 1.0f;
    m_pWorldMatrix = NULL;
    m_kind = 0;
    // m_bracketName is intentionally not cleared here (keeps the recycled pool byte until bound).
}

// 0xC518B0 (reached from the slot-0 deleting thunk 0xC51E40, which the compiler generates).
CRTSocket::~CRTSocket()
{
    m_pParent = NULL;
    m_pPrimitive = NULL;
    m_pBranch = NULL;
    m_children.clear();

    if (m_pPose)
    {
        g_matrixPool192_11143C0.Free(m_pPose);
        m_pPose = NULL;
    }
    if (m_pWorldMatrix)
    {
        g_matrixPool64_1112F10.Free(m_pWorldMatrix);
        m_pWorldMatrix = NULL;
    }

    // Each owned AniState value returns to its pool (its own map is torn down by ~AniState). The map
    // nodes and the list/map sentinels are then freed by the compiler-emitted member destruction.
    for (LMap<DWORD, AniState*>::Type::iterator it = m_aniStates.begin(); it != m_aniStates.end(); ++it)
        g_aniStatePool_1114410.Delete(it->second);
}

// ------------------------------------------------------------------------------------------------
// Binding / state
// ------------------------------------------------------------------------------------------------

// slot 1 (0xC50A40)
int CRTSocket::BindPrimitiveSocket(CRTBranch* pBranch, SPrimSocketDesc* pPrimitive)
{
    m_pBranch = pBranch;
    m_pPrimitive = pPrimitive;

    // The primitive's name through its vtable slot 2 (GetName). The original selects the LString SSO
    // buffer or heap pointer by capacity; LString::c_str() reproduces that selection.
    typedef const LString* (__thiscall* FnGetName)(SPrimSocketDesc* self);
    FnGetName getName = reinterpret_cast<FnGetName>(pPrimitive->vftable[2]);
    const LString* pName = getName(pPrimitive);

    if (pName->c_str()[0] == '[')
        m_bracketName = 1;
    return 1;
}

// 0xC479F0
void CRTSocket::SetDirty(char bDirty)
{
    if (bDirty)
        m_flags |= 1u;
    else
        m_flags &= ~1u;
}

// 0xC4FB00: DOCUMENTED STUB.
//
// The original rebuilds this socket's links from its source primitive:
//   m_children.clear();
//   m_pParent = m_pPrimitive->hasParent ? <branch socket for the primitive's parent-bone name> : NULL;
//   for each child primitive in m_pPrimitive's child list:
//       resolve the child's name (primitive vtable slot 2) to a CRTSocket* in m_pBranch's socket map,
//       push_back it into m_children, and recurse into it.
//
// TODO: not ported. Two of its foreign helpers cannot be pinned confidently from the available analysis:
// the parent-socket lookup (0xC2C820) is a single-argument __thiscall whose receiver is the parent-bone
// name LString, which contradicts the two-argument FindBranchSocket(branch, name) contract elsewhere, and
// the child lookup (0xC2C530) returns an open-coded branch-map iterator whose value extraction is not
// verifiable without the branch socket-map internals. Reconstructing these would mean inventing foreign
// structure accesses from a disputed decompile, which PORTING_RULES forbids. Left as a stub + TODO per
// the batch brief; the surrounding CRTSocket port is complete.
void CRTSocket::ResolveSocketHierarchy()
{
    m_children.clear();   // the only step that is unambiguous (child list is reset before rebuild)
}
