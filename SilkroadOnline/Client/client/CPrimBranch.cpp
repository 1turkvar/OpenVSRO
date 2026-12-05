#include "CPrimBranch.h"
#include "CGlobalObj.h"   // g_GlobalObj (0x01112FB0): the render context
#include <string.h>   // memset, memcpy
#include "GFXFileManager/JArchiveFm.h"   // real CJArchiveFm reader + IFileManager (OpenArchive slot 10)
#include "client/BoneData.h"             // BoneData (the promoted bone record; this TU keeps the CPrimBranchNode alias)
#include "EngineCommon/MemPool.h"        // CMemPool (the bone record pool)

// Foreign callees resolved through the sro_client coverage index (house style: named typed externs at
// their original address; the real symbols resolve at the final client link). This TU compiles into the
// client lib only. CPrim base members (CPrim::OnQueryName / WriteToArchive / ReadFromArchive /
// CheckFileSignature / CreatePrimByFormat / ReleaseElement / ClearElements / ~CPrim) are the already-ported
// real symbols and are called directly.

// -- resource / archive ----------------------------------------------------------------------------------
// The archive reader is the ported CJArchiveFm (Write/ReadValue/Refill/Flush/dtor), opened through the
// real IFileManager::OpenArchive; no local stack image or method externs.

// -- CRT / library ---------------------------------------------------------------------------------------
extern "C" size_t __cdecl _mbstrlen(const char* s);               // 0xCC8378
extern "C" const char* unknown_libname_4(const char* s);          // 0x402BF0 CRT mbcs string helper

// -- PrimSkeleton.obj free helpers (index owner 'free'; names still sub_XXXX, kept verbatim + comment) ----
extern DWORD* sub_BF9CC0(int pSlot);          // 0xBF9CC0 initialise one runtime pose-slot (quaternion part)
extern int   sub_BF9880(int pVector, int count, int fill);  // 0xBF9880 reserve/resize CPrim::m_elements
extern DWORD* sub_BFA490(char one);           // 0xBFA490 std::_Tree::_Buynode raw allocate (lib:stl)
extern int   sub_BFAC50(char one);             // 0xBFAC50 std::_Tree insert rebalance (lib:stl)
extern char  sub_49E490(int line, int file, const char* expr, char dummy); // 0x49E490 BSAssertDialog (dev)

// Bone record built by AllocBoneRecord (BoneData::BoneData) and filled by ReadBoneRecord. Promoted to its own
// header as BoneData (so CPrimNode can reference it by type); this TU keeps the historical spelling.
typedef BoneData CPrimBranchNode;

// A child bone element (produced by CPrim::CreatePrimByFormat(1|2)). Lightweight node, NOT a CPrim; only
// the fields the hierarchy code touches are named.
struct CPrimBranchElement
{
    void*  vftable;          // +0x00
    int    format;           // +0x04  0/1/2 per-format pool selector
    void*  owner;            // +0x08  the CPrimBranch that owns this element
    int    parentHandle;     // +0x0C  resolved parent element (hierarchy)
    void*  record;           // +0x10  the CPrimBranchNode this element was built from
    BYTE   _pad14[0x18 - 0x14];
    int    childListHead;    // +0x18  child-element list head (std::_Tree)
    BYTE   _pad1C[0x20 - 0x1C];
    int    poseBufferProxy;  // +0x20  runtime pose buffer base
};
C_ASSERT(offsetof(CPrimBranchElement, owner)       == 0x08);
C_ASSERT(offsetof(CPrimBranchElement, record)      == 0x10);
C_ASSERT(offsetof(CPrimBranchElement, poseBufferProxy) == 0x20);

// std::_Tree<...>::_Node image (left / parent / right pointers first), as the emitted node helpers see it.
struct TreeNode
{
    DWORD* left;    // +0x00
    DWORD* parent;  // +0x04
    DWORD* right;   // +0x08
};

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xBFB0C0
CPrimBranch::CPrimBranch()
{
    // CPrim::CPrim already ran. m_pairs / m_triples / m_meshName default-construct empty (their proxy words
    // are left untouched, as the original). Set the two scalars and the physics tuning block.
    m_dw74      = 0;
    m_axis[0]   = 0.0f;
    m_axis[1]   = 0.0f;
    m_axis[2]   = 1.0f;
    m_gravity   = 9.8f;
    m_formatType = 2;   // skeleton ("JMXVBSK"/KSB) format selector
}

// 0xBFB170 (scalar-deleting thunk 0xBFB260, compiler re-emitted)
CPrimBranch::~CPrimBranch()
{
    // The original reinstalls the CPrimBranch vftable, runs CPrim::ClearElements, frees the mesh-name heap
    // buffer and both payload vectors, then CPrim::~CPrim. m_pairs / m_triples / m_meshName are freed by
    // their implicit destructors; ClearElements releases the base child handles.
    CPrim::ClearElements();
}

// ------------------------------------------------------------------------------------------------
// Load (vtable slot 1) - 0xBFB580
// ------------------------------------------------------------------------------------------------

int CPrimBranch::OnQueryName(void* pNamePath, int nContext)
{
    // Base stores pNamePath into CPrim::m_name.
    if (!CPrim::OnQueryName(pNamePath, nContext))
        return 0;

    int loaded = 0;

    CJArchiveFm ar;

    IFileManager* fm = g_GlobalObj.GetFileManager(0);
    const char* path = ((LString*)pNamePath)->c_str();

    if (fm->OpenArchive(&ar, path, 0x80000000 /*GENERIC_READ*/, 0) && CheckFileSignature(&ar))
    {
        int count = 0;
        ar.ReadValue(count);                              // one 4-byte bone-record count
        sub_BF9880((int)&m_elements, count, 0);            // reserve one element slot per bone record

        for (int i = 0; i < count; ++i)
        {
            CPrimBranchNode* record = AllocBoneRecord();
            ReadBoneRecord(ar, record);

            // Format byte selects the child primitive kind (0 -> format 1, 1 -> format 2).
            void* child;
            if (record->flag == 0)
                child = (void*)CPrim::CreatePrimByFormat(1, 0);
            else if (record->flag == 1)
                child = (void*)CPrim::CreatePrimByFormat(2, 0);
            else
                child = 0;

            // child->OnQueryName(archive, this) (vtable slot 1).
            typedef int (__thiscall* FnChildLoad)(void*, void*, void*);
            if (!((FnChildLoad)(*(void***)child)[1])(child, &ar, this))
            {
                CPrim::ReleaseElement((int)child);
                goto done;
            }

            ApplyRecordTransforms((DWORD*)child, (int)record);
            m_elements[i] = (int)child;
        }

        // Link the hierarchy starting from the first child element.
        if (!m_elements.empty())
            LinkHierarchy(*(int**)&m_elements[0]);

        // The original then reads two trailing "nCount == 0" sections and pops a dev BSAssertDialog on a
        // non-zero count (PrimSkeleton.cpp lines 328/337); those asserts are suppressed in retail.
        loaded = 1;
    }

done:
    ar.Flush();            // flush, then the stack object's destructor flushes again and closes the file
    return loaded;
}

// ------------------------------------------------------------------------------------------------
// Serialize name (vtable slot 3) - 0xBFA0F0
// ------------------------------------------------------------------------------------------------

int CPrimBranch::WriteToArchive(CJArchiveFm* pAr, int nFlags)
{
    // Write the base prim name first, then append the mesh-name string (length prefix + bytes).
    if (!CPrim::WriteToArchive(pAr, nFlags))
        return 0;

    const char* name = m_meshName.c_str();
    size_t length = _mbstrlen(name);
    pAr->Write((const char*)&length, 4);
    pAr->Write(name, (UINT)length);
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Read back (vtable slot 4) - 0xBFAD90
// ------------------------------------------------------------------------------------------------

int CPrimBranch::ReadFromArchive(CJArchiveFm* pAr, BOOL bKeepData)
{
    if (!CPrim::ReadFromArchive(pAr, bKeepData))
        return 0;
    pAr->ReadString(m_meshName);   // the mesh name WriteToArchive appended
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Bone-record build / read - 0xBFB430 / 0xBFB350 / 0xBFAE90 / 0xBF9FD0 / 0xBF9E60
// ------------------------------------------------------------------------------------------------

// 0x01113AC0: the bone record pool ("S00043").
CMemPool<0x5330303034330000ULL, BoneData, 1000, 1> g_boneDataPool_1113AC0;

// 0xBFB430 (0xBFB350 is the record's constructor, BoneData::BoneData)
BoneData* CPrimBranch::AllocBoneRecord()
{
    return g_boneDataPool_1113AC0.New();
}

// 0xBFAE90
CJArchiveFm& CPrimBranch::ReadBoneRecord(CJArchiveFm& ar, BoneData* pRecord)
{
    ar.ReadValue(pRecord->flag);
    ar.ReadString(pRecord->name1);
    ar.ReadString(pRecord->name2);
    ReadTransform(ar, pRecord->transform0);
    ReadTransform(ar, pRecord->transform1);
    ReadTransform(ar, pRecord->transform2);

    // A counted list of child bone names.
    int nChildren = 0;
    ar.ReadValue(nChildren);
    for (int i = nChildren; i > 0; --i)
    {
        LString strChild;
        ar.ReadString(strChild);
        pRecord->childNames.insert(strChild);
    }
    return ar;
}

// 0xBF9FD0: the quaternion (four floats, one by one) then the translation (one 12-byte read).
CJArchiveFm& CPrimBranch::ReadTransform(CJArchiveFm& ar, float* pTransform)
{
    for (int i = 0; i < 4; ++i)
        ar.ReadValue(pTransform[i]);
    ar.Read(reinterpret_cast<char*>(&pTransform[4]), 3 * sizeof(float));
    return ar;
}

// 0xBF9E60
int CPrimBranch::ApplyRecordTransforms(DWORD* pPlayer, int pRecord)
{
    CPrimBranchElement* elem = (CPrimBranchElement*)pPlayer;
    elem->record = (void*)pRecord;

    int result = 0;
    int poseOffset = 0;
    for (int i = 0; i < 84; i += 28)       // the three transforms (stride 28 bytes)
    {
        CPrimBranchNode* record = (CPrimBranchNode*)elem->record;
        sub_BF9CC0((int)record + 60 + i);  // build the quaternion part of the pose slot

        // Copy the 3-float translation (at record + 76 + i) into the runtime pose buffer slot.
        int* translation = (int*)((char*)record + 76 + i);
        int* poseSlot = (int*)((char*)elem->poseBufferProxy + poseOffset + 48);
        poseSlot[0] = translation[0];
        poseSlot[1] = translation[1];
        result      = translation[2];
        poseSlot[2] = result;
        poseOffset += 64;
    }
    return result;
}

// ------------------------------------------------------------------------------------------------
// Child lookup / hierarchy linking - 0xBFA720 / 0xBFAFD0
// ------------------------------------------------------------------------------------------------

// 0xBFA720
int CPrimBranch::FindChildByName(DWORD* pOwner, int pName)
{
    CPrimBranch* owner = (CPrimBranch*)pOwner;
    const char* wanted = (const char*)unknown_libname_4((const char*)pName);

    for (LVector<int>::Type::iterator it = owner->m_elements.begin(); it != owner->m_elements.end(); ++it)
    {
        void* element = (void*)*it;
        // element->vtable[2]() returns the element's name holder; its name is an LString at +0x04.
        typedef void* (__thiscall* FnGetNameHolder)(void*);
        char* holder = (char*)((FnGetNameHolder)(*(void***)element)[2])(element);
        const char* name = (*(DWORD*)(holder + 24) < 0x10u) ? (holder + 4) : *(const char**)(holder + 4);
        if (!_stricmp(name, wanted))
            return (int)element;
    }
    return 0;
}

// 0xBFAFD0
void CPrimBranch::LinkHierarchy(int* pNode)
{
    CPrimBranchElement* element = (CPrimBranchElement*)pNode;
    CPrimBranchNode*    record  = (CPrimBranchNode*)element->record;
    CPrimBranch*        owner   = (CPrimBranch*)element->owner;

    // Resolve this element's parent by the record's parent name (name2), unless empty.
    LString* parentName = (LString*)&record->name2;
    if (*(DWORD*)((char*)parentName + 0x14) == 0)   // length == 0
        element->parentHandle = 0;
    else
        element->parentHandle = FindChildByName((DWORD*)owner, (int)&record->name2);

    // In-order walk of the record's child-name map; resolve each name to a child element, link it, recurse.
    for (LSet<LString>::Type::const_iterator it = record->childNames.begin(); it != record->childNames.end(); ++it)
    {
        int childHandle = FindChildByName((DWORD*)owner, (int)&*it);
        if (childHandle)
        {
            // Push the resolved child into this element's child list, then descend.
            int listHead = element->childListHead;
            DWORD* inserted = BuyTreeNode(listHead, *(int*)(listHead + 4), (DWORD*)&childHandle);
            sub_BFAC50(1);
            *(int*)(listHead + 4) = (int)inserted;
            *(int*)inserted[1] = (int)inserted;
            LinkHierarchy((int*)childHandle);
        }
    }
}

// ------------------------------------------------------------------------------------------------
// std::map red-black tree node helpers (emitted template instantiations)
// ------------------------------------------------------------------------------------------------

// 0xBFA9A0
DWORD* CPrimBranch::BuyTreeNode(int left, int right, DWORD* pKey)
{
    DWORD* node = sub_BFA490((char)1);
    if (node)
        node[0] = left;
    if (node != (DWORD*)-4)
        node[1] = right;
    if (node != (DWORD*)-8)
        node[2] = *pKey;
    return node;
}

// 0xBFADD0
int CPrimBranch::InsertTreeNodeAtHead(int nTree, int nHead, DWORD* pKey)
{
    DWORD* node = BuyTreeNode(nHead, *(int*)(nHead + 4), pKey);
    int result = sub_BFAC50(1);
    *(int*)(nHead + 4) = (int)node;
    *(int*)node[1] = (int)node;
    return result;
}

// 0xBFAE30
int CPrimBranch::InsertTreeNode(int* pTree, DWORD* pKey)
{
    int head = pTree[1];
    DWORD* node = BuyTreeNode(head, *(int*)(head + 4), pKey);
    int result = sub_BFAC50(1);
    *(int*)(head + 4) = (int)node;
    *(int*)node[1] = (int)node;
    return result;
}

// 0xBFAE10 / 0xBFAE20 / 0xBFAE70 / 0xBFAE80 (four emitted copies: zero left/right/parent and return)
DWORD* CPrimBranch::InitTreeNodeA(DWORD* pNode) { pNode[1] = 0; pNode[2] = 0; pNode[3] = 0; return pNode; }
DWORD* CPrimBranch::InitTreeNodeB(DWORD* pNode) { pNode[1] = 0; pNode[2] = 0; pNode[3] = 0; return pNode; }
DWORD* CPrimBranch::InitTreeNodeC(DWORD* pNode) { pNode[1] = 0; pNode[2] = 0; pNode[3] = 0; return pNode; }
DWORD* CPrimBranch::InitTreeNodeD(DWORD* pNode) { pNode[1] = 0; pNode[2] = 0; pNode[3] = 0; return pNode; }

// ------------------------------------------------------------------------------------------------
// Misc emitted template bodies
// ------------------------------------------------------------------------------------------------

// 0xBF9EC0: checked std::vector<int>::operator[]
int CPrimBranch::VectorAt(DWORD* pVec, unsigned int index)
{
    int first = pVec[11];
    if (first && index < (unsigned int)((pVec[12] - first) >> 2))
        return *(int*)(first + 4 * index);
    // _invalid_parameter_noinfo() fires here in the original's checked build (dropped in retail).
    return *(int*)(pVec[11] + 4 * index);
}

// 0xBF9F80: iterator-image construct {0, a2} then overwrite [0] with a3 (invalid-arg checked).
DWORD* CPrimBranch::InitPairImage(DWORD* pImage, int nContainer, int nPtr)
{
    pImage[0] = 0;
    pImage[1] = nContainer;
    pImage[0] = nPtr;
    return pImage;
}

// 0xBFA0C0 / 0xBFA0E0 / 0xBF9F40 (trivial "return this" emitted template bodies)
void* CPrimBranch::IdentityA(void* p, int) { return p; }
void* CPrimBranch::IdentityB(void* p, int) { return p; }
void* CPrimBranch::IdentityC(void* p, int) { return p; }
