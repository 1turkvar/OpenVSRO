#include "CRTBranch.h"
#include "BSLib/BSDebug.h"   // BSAssertDialog (0x49E490)
#include "CRTSkeleton.h"     // FindBranchContainingSocket (0xC2C890)
#include "CRTBone.h"         // the bone sockets (g_runtimeBonePool)
#include "CRTDummy.h"        // the dummy sockets (g_runtimeDummyPool)
#include <intrin.h>   // __debugbreak
#include <string.h>   // _stricmp

// ==================================================================================================
// The runtime sockets are the real CRTSocket (CRTBone / CRTDummy from their pools). The socket-name
// lookup of a branch (0xC2C820) is reached through a typed __thiscall function pointer (VC2005 forbids
// declaring a free __thiscall function, so the ECX receiver is the first pointer parameter); it is an
// unresolved extern in the FAST client_lib and resolves when its owner lands. m_primitive is a REAL
// (ported) CPrimBranch, so its socket source is reached by member.
// ==================================================================================================

// 0xC4BF70 (__cdecl): a runtime socket back to the pool of its kind (m_kind 1 bone, 2 dummy; any other
// kind is left alone).
static void ReleaseRuntimeSocket(CRTSocket* socket)
{
    switch (socket->m_kind)
    {
    case 1: g_runtimeBonePool.Delete(static_cast<CRTBone*>(socket));   break;   // 0xC4AEE0
    case 2: g_runtimeDummyPool.Delete(static_cast<CRTDummy*>(socket)); break;   // 0xC4AFF0
    }
}

// --- the skeleton branch-registry lookup: `name` in one branch's socket name map, or NULL. ---------
extern CRTSocket* (__thiscall* FindBranchSocket)(CRTBranch* branch, const LString* name);                 // 0xC2C820


// Source compiland named by the original's failure diagnostic.
static const char s_szRTSkeletonFile[] =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\RTSkeleton.cpp";

// The source socket primitive's name accessor (primitive vtable slot 2, +0x08).
typedef const LString* (__thiscall* FnGetSocketName)(SPrimSocketDesc* self);

// --------------------------------------------------------------------------------------------------
// Lifecycle
// --------------------------------------------------------------------------------------------------

// 0xC513C0
CRTBranch::CRTBranch()
{
    // The vptr and every container member (child list, socket vector, name hash map, four record vectors)
    // are compiler-constructed here, matching the original's inlined sentinel/head allocations. Only the
    // scalars are set explicitly.
    m_owner = NULL;
    m_attachmentBranch = NULL;
    m_attachmentSocket = NULL;
    m_primitive = NULL;
    m_enabled = 1;
    m_slotId = -1;
    m_fieldA0 = 0;
    m_scale = 1.0f;
}

// 0xC514A0 (reached from the slot-0 deleting thunk 0xC51C10, which the compiler generates).
CRTBranch::~CRTBranch()
{
    ReleaseSocketState();
    // m_socketByName, m_sockets, the four record vectors and m_childBranches tear themselves down here
    // (compiler-generated reverse member destruction), matching the original's inlined container teardown.
}

// 0xC50AA0
void CRTBranch::ReleaseSocketState()
{
    // Return every runtime socket to its pool, then drop the socket/record/name containers (their backing
    // allocation is retained, as in the original). BUG("ReleaseSocketState dereferences stale socket
    // entries"): on a CreateSockets failure the vector still holds null / unvisited entries, which
    // ReleaseRuntimeSocket dereferences (+0x90) without a null check.
    for (LVector<CRTSocket*>::Type::iterator it = m_sockets.begin(); it != m_sockets.end(); ++it)
        ReleaseRuntimeSocket(*it);
    m_sockets.clear();

    m_records58.clear();
    m_records68.clear();
    m_records88.clear();
    m_records78.clear();

    m_primitive = NULL;
    m_owner = NULL;
    m_attachmentSocket = NULL;

    // BUG("ReleaseSocketState leaves attachmentBranch and childBranches stale"): +0x08 and +0x10 are not
    // touched here (only the constructor and ResetResolvedAttachment reset them).
    m_socketByName.clear();
}

// --------------------------------------------------------------------------------------------------
// Attachment resolution
// --------------------------------------------------------------------------------------------------

// 0xC4C1E0
void CRTBranch::ResetResolvedAttachment()
{
    m_attachmentBranch = NULL;
    m_attachmentSocket = NULL;
    m_childBranches.clear();

    // If a first socket exists and it is a bone, drop its attachment. BUG("ResetResolvedAttachment
    // assumes nonempty valid socket storage"): front() is only reached under the nonempty guard.
    if (!m_sockets.empty())
    {
        CRTSocket* firstSocket = m_sockets.front();
        if (firstSocket->m_kind == 1)   // bone
        {
            CRTBone* bone = static_cast<CRTBone*>(firstSocket);
            bone->m_pParent = NULL;
            bone->m_attachMode = 0;
        }
    }
}

// 0xC4FC70
int CRTBranch::ResolveAttachment()
{
    // Requires a valid primitive with a non-empty mesh name.
    if (m_primitive->m_meshName.empty())
        return 0;

    CRTBranch* containingBranch = m_owner->FindBranchContainingSocket(m_primitive->m_meshName, NULL);
    if (!containingBranch)
        return 0;
    m_attachmentBranch = containingBranch;

    // Second (redundant, per the original) lookup of the socket inside the containing branch.
    m_attachmentSocket = FindBranchSocket(containingBranch, &m_primitive->m_meshName);

    // BUG("ResolveAttachment can append duplicate branch links"): this is pushed with no de-duplication.
    m_attachmentBranch->m_childBranches.push_back(this);

    // BUG("ResolveAttachment assumes nonempty valid socket storage"): sockets[0] is read unconditionally.
    CRTSocket* firstSocket = m_sockets.front();
    if (firstSocket->m_kind == 1)   // bone
    {
        CRTBone* bone = static_cast<CRTBone*>(firstSocket);
        bone->m_pParent = m_attachmentSocket;
        bone->m_attachMode = (m_attachmentSocket != NULL);
    }
    // Returns 1 even when the second lookup produced a null socket.
    return 1;
}

// --------------------------------------------------------------------------------------------------
// Socket creation
// --------------------------------------------------------------------------------------------------

// 0xC51EF0
int CRTBranch::CreateSockets(CRTSkeleton* owner, CPrimBranch* primitive, int slotId)
{
    ReleaseSocketState();

    m_owner = owner;
    m_primitive = primitive;
    m_slotId = slotId;

    // The source socket primitives are the primitive's child-element handles (CPrim::m_elements, +0x28);
    // each int handle is a child socket descriptor.
    LVector<int>::Type& source = primitive->m_elements;
    const int count = static_cast<int>(source.size());

    m_sockets.reserve(count);
    m_sockets.resize(count, static_cast<CRTSocket*>(NULL));

    for (int i = 0; i < count; ++i)
    {
        SPrimSocketDesc* prim = reinterpret_cast<SPrimSocketDesc*>(source[i]);

        // BUG("Unknown primitive socket kinds and pool allocation failures dereference null"): only
        // signed-short kinds 1/2 allocate; other kinds (and a dry pool) leave `socket` null, which the
        // virtual initialise call below then dereferences.
        CRTSocket* socket = NULL;
        switch (static_cast<short>(prim->kind))
        {
        case 1: socket = g_runtimeBonePool.New();  break;   // 0xC51D30
        case 2: socket = g_runtimeDummyPool.New(); break;   // 0xC51E80
        }

        if (!socket->BindPrimitiveSocket(this, prim))   // socket vtable slot 1
        {
            // The diagnostic names the failed socket's primitive. The original selects the LString's SSO
            // buffer or heap pointer by its capacity; LString::c_str() reproduces that selection.
            FnGetSocketName getName = reinterpret_cast<FnGetSocketName>(socket->m_pPrimitive->vftable[2]);
            const LString* failedName = getName(socket->m_pPrimitive);
            if (!BSAssertDialog(763, s_szRTSkeletonFile, "Skeleton Create Failed. [%s]", failedName->c_str()))
                __debugbreak();

            // BUG("CreateSockets failure preserves partially constructed branch state"): only the failed
            // socket is released; earlier sockets/name entries and the null-padded vector tail remain.
            ReleaseRuntimeSocket(socket);
            return 0;
        }

        m_sockets[i] = socket;

        // Name the socket by its primitive's name (primitive vtable slot 2). A duplicate name overwrites
        // the mapped socket; both objects remain owned by m_sockets.
        FnGetSocketName getName = reinterpret_cast<FnGetSocketName>(socket->m_pPrimitive->vftable[2]);
        const LString* socketName = getName(socket->m_pPrimitive);
        m_socketByName[*socketName] = socket;
    }

    // BUG("CreateSockets assumes at least one primitive socket"): with count 0, front() hits the checked
    // STL out-of-range handler and the original still proceeds toward the dereference.
    m_sockets.front()->ResolveSocketHierarchy();   // 0xC4FB00
    return 1;
}

// 0xBCE230 (objengine\ResObject.cpp): a linear walk of the sockets comparing each primitive's name
// (primitive vtable slot 2) with _stricmp; the name map m_socketByName is not consulted.
CRTSocket* CRTBranch::FindSocketByName(const LString* name, int* pnIndex)
{
    const int nCount = static_cast<int>(m_sockets.size());
    for (int i = 0; i < nCount; ++i)
    {
        CRTSocket* socket = m_sockets[i];
        FnGetSocketName getName = reinterpret_cast<FnGetSocketName>(socket->m_pPrimitive->vftable[2]);
        if (_stricmp(getName(socket->m_pPrimitive)->c_str(), name->c_str()) == 0)
        {
            if (pnIndex)
                *pnIndex = i;
            return m_sockets[i];
        }
    }
    return NULL;
}
