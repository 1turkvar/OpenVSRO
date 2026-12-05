#include "CRTBranch.h"
#include "BSLib/BSDebug.h"   // BSAssertDialog (0x49E490)
#include <intrin.h>   // __debugbreak
#include <string.h>   // _stricmp

// ==================================================================================================
// Foreign sub-objects reached from here. The runtime socket classes (CRTSocket base, CRTBone / CRTDummy)
// and the owning CRTSkeleton are not yet ported, so each is modelled as the minimal typed view the branch
// touches, and their non-member helpers are reached through typed __thiscall function pointers (VC2005
// forbids declaring a free __thiscall function, so the ECX receiver is the first pointer parameter).
// They are unresolved externs in the FAST client_lib (a .lib with no exe link) and resolve when their
// owners land. m_primitive is a REAL (ported) CPrimBranch, so its socket source is reached by member.
// ==================================================================================================

// One child "socket primitive" held as an int handle in CPrimBranch::m_elements (CPrim +0x28). Only its
// kind (+0x04) and its name accessor (vtable slot 2, +0x08) are touched here.
struct SPrimSocketDesc
{
    void** vftable;   // +0x00; slot 2 (+0x08) = const LString* GetName()
    DWORD  kind;      // +0x04; low signed 16 bits select bone(1) / dummy(2)
};
C_ASSERT(offsetof(SPrimSocketDesc, kind) == 0x04);

// Runtime socket (CRTSocket base; CRTBone adds the +0xA0 attachment flag). Bounded prefix view through
// the attachment flag; the uninterpreted middle holds the foreign class's own transforms/containers, so
// CRTBranch never copies or destructs this view by value.
struct SRTSocket
{
    void**           vftable;      // +0x00; slot 1 (+0x04) = int Initialize(CRTBranch*, SPrimSocketDesc*)
    SPrimSocketDesc* primitive;    // +0x04  the source socket primitive (set by Initialize)
    CRTBranch*       branch;       // +0x08  owning branch
    SRTSocket*       parent;       // +0x0C  attachment parent socket
    BYTE             field10[0x80];// +0x10..+0x8F
    DWORD            kind;         // +0x90  1 = bone, 2 = dummy
    BYTE             field94[0x0C];// +0x94..+0x9F
    DWORD            hasAttachment;// +0xA0  (bone only) nonzero when parent is set
};
C_ASSERT(offsetof(SRTSocket, primitive)     == 0x04);
C_ASSERT(offsetof(SRTSocket, branch)        == 0x08);
C_ASSERT(offsetof(SRTSocket, parent)        == 0x0C);
C_ASSERT(offsetof(SRTSocket, kind)          == 0x90);
C_ASSERT(offsetof(SRTSocket, hasAttachment) == 0xA0);

// --- runtime socket pool allocators (0xC51D30 bone / 0xC51E80 dummy). Each takes its pool global as the
//     __thiscall receiver (ECX) and returns a constructed runtime socket, or NULL when the pool is dry. --
extern SRTSocket* (__thiscall* AllocateRuntimeBone)(void* pool);    // 0xC51D30 (bone pool @0x1114468)
extern SRTSocket* (__thiscall* AllocateRuntimeDummy)(void* pool);   // 0xC51E80 (dummy pool @0x11144C0)
extern char g_runtimeBonePool;    // 0x1114468  CMemPool<...,CRTBone,1000,1>
extern char g_runtimeDummyPool;   // 0x11144C0  CMemPool<...,CRTDummy,...>

// --- release a runtime socket back to its pool, dispatched by kind (+0x90): 1 -> bone, 2 -> dummy.
//     __cdecl pointer parameter. No ordinary delete: pooled objects return through their pool. ----------
extern int ReleaseRuntimeSocket(SRTSocket* socket);   // 0xC4BF70

// --- CRTSkeleton (unported) and the skeleton branch-registry lookups. -------------------------------
//     FindBranchContainingSocket walks the skeleton's branch list, returning the first branch whose name
//     map holds `name` (and optionally the matching socket through outSocket).
extern CRTBranch* (__thiscall* FindBranchContainingSocket)(CRTSkeleton* skeleton, const LString* name, SRTSocket** outSocket); // 0xC2C890
//     FindBranchSocket looks `name` up in one branch's socket name map, returning the socket or NULL.
extern SRTSocket* (__thiscall* FindBranchSocket)(CRTBranch* branch, const LString* name);                 // 0xC2C820
//     ResolveSkeletonSocketHierarchy rebuilds parent/child socket links from the root runtime socket.
extern void (__thiscall* ResolveSkeletonSocketHierarchy)(SRTSocket* rootSocket);                          // 0xC4FB00


// Source compiland named by the original's failure diagnostic.
static const char s_szRTSkeletonFile[] =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\RTSkeleton.cpp";

// Virtual-call contracts observed in CreateSockets.
typedef int           (__thiscall* FnInitializeSocket)(SRTSocket* self, CRTBranch* branch, SPrimSocketDesc* prim); // socket vtable slot 1 (+0x04)
typedef const LString* (__thiscall* FnGetSocketName)(SPrimSocketDesc* self);                                       // primitive vtable slot 2 (+0x08)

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
    for (LVector<SRTSocket*>::Type::iterator it = m_sockets.begin(); it != m_sockets.end(); ++it)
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
        SRTSocket* firstSocket = m_sockets.front();
        if (firstSocket->kind == 1)   // bone
        {
            firstSocket->parent = NULL;
            firstSocket->hasAttachment = 0;
        }
    }
}

// 0xC4FC70
int CRTBranch::ResolveAttachment()
{
    // Requires a valid primitive with a non-empty mesh name.
    if (m_primitive->m_meshName.empty())
        return 0;

    CRTBranch* containingBranch = FindBranchContainingSocket(m_owner, &m_primitive->m_meshName, NULL);
    if (!containingBranch)
        return 0;
    m_attachmentBranch = containingBranch;

    // Second (redundant, per the original) lookup of the socket inside the containing branch.
    m_attachmentSocket = FindBranchSocket(containingBranch, &m_primitive->m_meshName);

    // BUG("ResolveAttachment can append duplicate branch links"): this is pushed with no de-duplication.
    m_attachmentBranch->m_childBranches.push_back(this);

    // BUG("ResolveAttachment assumes nonempty valid socket storage"): sockets[0] is read unconditionally.
    SRTSocket* firstSocket = m_sockets.front();
    if (firstSocket->kind == 1)   // bone
    {
        firstSocket->parent = m_attachmentSocket;
        firstSocket->hasAttachment = (m_attachmentSocket != NULL);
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
    m_sockets.resize(count, static_cast<SRTSocket*>(NULL));

    for (int i = 0; i < count; ++i)
    {
        SPrimSocketDesc* prim = reinterpret_cast<SPrimSocketDesc*>(source[i]);

        // BUG("Unknown primitive socket kinds and pool allocation failures dereference null"): only
        // signed-short kinds 1/2 allocate; other kinds (and a dry pool) leave `socket` null, which the
        // virtual initialise call below then dereferences.
        SRTSocket* socket = NULL;
        switch (static_cast<short>(prim->kind))
        {
        case 1: socket = AllocateRuntimeBone(&g_runtimeBonePool);   break;   // 0xC51D30
        case 2: socket = AllocateRuntimeDummy(&g_runtimeDummyPool); break;   // 0xC51E80
        }

        FnInitializeSocket initializeSocket = reinterpret_cast<FnInitializeSocket>(socket->vftable[1]);
        if (!initializeSocket(socket, this, prim))
        {
            // The diagnostic names the failed socket's primitive. The original selects the LString's SSO
            // buffer or heap pointer by its capacity; LString::c_str() reproduces that selection.
            FnGetSocketName getName = reinterpret_cast<FnGetSocketName>(socket->primitive->vftable[2]);
            const LString* failedName = getName(socket->primitive);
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
        FnGetSocketName getName = reinterpret_cast<FnGetSocketName>(socket->primitive->vftable[2]);
        const LString* socketName = getName(socket->primitive);
        m_socketByName[*socketName] = socket;
    }

    // BUG("CreateSockets assumes at least one primitive socket"): with count 0, front() hits the checked
    // STL out-of-range handler and the original still proceeds toward the dereference.
    ResolveSkeletonSocketHierarchy(m_sockets.front());
    return 1;
}

// 0xBCE230 (objengine\ResObject.cpp): a linear walk of the sockets comparing each primitive's name
// (primitive vtable slot 2) with _stricmp; the name map m_socketByName is not consulted.
SRTSocket* CRTBranch::FindSocketByName(const LString* name, int* pnIndex)
{
    const int nCount = static_cast<int>(m_sockets.size());
    for (int i = 0; i < nCount; ++i)
    {
        SRTSocket* socket = m_sockets[i];
        FnGetSocketName getName = reinterpret_cast<FnGetSocketName>(socket->primitive->vftable[2]);
        if (_stricmp(getName(socket->primitive)->c_str(), name->c_str()) == 0)
        {
            if (pnIndex)
                *pnIndex = i;
            return m_sockets[i];
        }
    }
    return NULL;
}
