#include "CPrimBranch.h"
#include <string.h>   // memset, memcpy

// Foreign callees resolved through the sro_client coverage index (house style: named typed externs at
// their original address; the real symbols resolve at the final client link). This TU compiles into the
// client lib only. CPrim base members (CPrim::OnQueryName / WriteNameToArchive / OnValidate /
// CheckFileSignature / CreatePrimByFormat / ReleaseElement / ClearElements / ~CPrim) are the already-ported
// real symbols and are called directly.

// -- resource / archive (same symbols the ported siblings use) -------------------------------------------
extern char  g_resourceRegistry;                                   // 0x01112FB0 resource/file-system registry
extern void* ResourceRegistry_GetSlot(void* self, int index);     // 0xBC1530 CResourceMgr::GetSlot
extern void  CJArchiveFm_ReadInt(void* pArchive, int* pOut);      // 0x410F50 read one 4-byte int
extern void  CJArchiveFm_Write(void* pArchive, const void* pBuf, unsigned int nLen); // 0x40EE60
extern void  CJArchiveFm_Flush(void* pArchive);                   // 0x40EEC0 CJArchiveFm::Flush
extern void  CJArchiveFm_Destruct(void* pArchive);                // 0x425D70 CJArchiveFm::~CJArchiveFm
extern char  CJArchiveFm_vftable;                                 // ??_7CJArchiveFm@@6B@ 0x00DD2BEC
extern void  CJArchiveFm_Refill(void* pArchive, unsigned int nNeed); // 0x40EBA0 CJArchiveFm::Refill

// -- CRT / library ---------------------------------------------------------------------------------------
extern "C" size_t __cdecl _mbstrlen(const char* s);               // 0xCC8378
extern "C" const char* unknown_libname_4(const char* s);          // 0x402BF0 CRT mbcs string helper
extern void  CPoolAlloc_Deallocate(void* pBlock, unsigned int n); // 0x402AE0 CPoolAlloc::Deallocate

// -- PrimSkeleton.obj free helpers (index owner 'free'; names still sub_XXXX, kept verbatim + comment) ----
extern void* sub_425400();                     // 0x425400 pool-allocate one raw bone record
extern DWORD* sub_BF9CC0(int pSlot);          // 0xBF9CC0 initialise one runtime pose-slot (quaternion part)
extern int   sub_BF9880(int pVector, int count, int fill);  // 0xBF9880 reserve/resize CPrim::m_elements
extern int   sub_A09210(void* pString);        // 0xA09210 deserialize/assign one std::string (archive bound in ecx)
extern int   sub_73ABB0(void* pList, void* pString);        // 0x73ABB0 append a name to the record's child-name list
extern int   sub_737400(void* pTreeHeader);    // 0x737400 std::_Tree default ctor (child-name map head)
extern int   sub_738FB0(int* pIter);           // 0x738FB0 std::_Tree iterator advance (_Inc)
extern DWORD* sub_BFA490(char one);           // 0xBFA490 std::_Tree::_Buynode raw allocate (lib:stl)
extern int   sub_BFAC50(char one);             // 0xBFAC50 std::_Tree insert rebalance (lib:stl)
extern char  sub_49E490(int line, int file, const char* expr, char dummy); // 0x49E490 BSAssertDialog (dev)

// Bone record built by AllocBoneRecord/InitBoneRecord and filled by ReadBoneRecord. A separate
// PrimSkeleton.obj value type; only the fields these 25 functions touch are named.
struct CPrimBranchNode
{
    BYTE    flag;            // +0x00  0 -> child format 1, 1 -> child format 2
    BYTE    _pad01[3];
    LString name1;           // +0x04  bone name (proxy +0x04, buffer +0x08)
    LString name2;           // +0x20  parent name (used by the hierarchy link)
    float   transform0[7];   // +0x3C  identity quaternion(4) + translation(3)
    float   transform1[7];   // +0x58
    float   transform2[7];   // +0x74
    void*   childMapProxy;   // +0x90  std::map<name, child> head (sub_737400)
    void**  childMapHead;    // +0x94
    int     childMapSize;    // +0x98
};
C_ASSERT(offsetof(CPrimBranchNode, name1)      == 0x04);
C_ASSERT(offsetof(CPrimBranchNode, transform0) == 0x3C);
C_ASSERT(offsetof(CPrimBranchNode, childMapProxy) == 0x90);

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

namespace {

// Stack image of the CJArchiveFm reader (identical to the ported siblings).
struct JArchive
{
    void*  vftable;        // +0x00
    void*  manager;        // +0x04
    HANDLE handle;         // +0x08
    BYTE   _managed[0x1C]; // +0x0C..+0x27
};

void InitArchive(JArchive* ar)
{
    ar->vftable = &CJArchiveFm_vftable;
    ar->manager = 0;
    ar->handle  = (HANDLE)-1;
    memset(ar->_managed, 0, sizeof(ar->_managed));
}

int OpenArchive(void* pFileManager, JArchive* ar, const char* path, DWORD access)
{
    typedef int (__thiscall* FnOpenArchive)(void*, JArchive*, const char*, DWORD, int);
    return ((FnOpenArchive)(*(void***)pFileManager)[10])(pFileManager, ar, path, access, 0);
}

} // namespace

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

int CPrimBranch::OnQueryName(void* pNamePath, int a3)
{
    // Base stores pNamePath into CPrim::m_name.
    if (!CPrim::OnQueryName(pNamePath, a3))
        return 0;

    int loaded = 0;

    JArchive ar;
    InitArchive(&ar);

    void* fm = ResourceRegistry_GetSlot(&g_resourceRegistry, 0);
    const char* path = ((LString*)pNamePath)->c_str();

    if (OpenArchive(fm, &ar, path, 0x80000000 /*GENERIC_READ*/) && CheckFileSignature(&ar))
    {
        int count = 0;
        CJArchiveFm_ReadInt(&ar, &count);
        sub_BF9880((int)&m_elements, count, 0);            // reserve one element slot per bone record

        for (int i = 0; i < count; ++i)
        {
            CPrimBranchNode* record = (CPrimBranchNode*)AllocBoneRecord();
            ReadBoneRecord((int)&ar, (BYTE*)record);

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
    CJArchiveFm_Flush(&ar);
    CJArchiveFm_Destruct(&ar);
    return loaded;
}

// ------------------------------------------------------------------------------------------------
// Serialize name (vtable slot 3) - 0xBFA0F0
// ------------------------------------------------------------------------------------------------

int CPrimBranch::WriteNameToArchive(void* pArchive, int a2)
{
    // Write the base prim name first, then append the mesh-name string (length prefix + bytes).
    if (!CPrim::WriteNameToArchive(pArchive, a2))
        return 0;

    const char* name = m_meshName.c_str();
    size_t length = _mbstrlen(name);
    CJArchiveFm_Write(pArchive, &length, 4);
    CJArchiveFm_Write(pArchive, name, (unsigned int)length);
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Validate (vtable slot 4) - 0xBFAD90
// ------------------------------------------------------------------------------------------------

int CPrimBranch::OnValidate(int a1, int a2)
{
    if (!CPrim::OnValidate(a1, a2))
        return 0;
    sub_A09210(&m_meshName);   // register/normalise the mesh name
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Bone-record build / read - 0xBFB430 / 0xBFB350 / 0xBFAE90 / 0xBF9FD0 / 0xBF9E60
// ------------------------------------------------------------------------------------------------

// 0xBFB430
void* CPrimBranch::AllocBoneRecord()
{
    void* raw = sub_425400();
    if (!raw)
        return 0;
    return InitBoneRecord(raw);
}

// 0xBFB350
void* CPrimBranch::InitBoneRecord(void* pRecord)
{
    CPrimBranchNode* node = (CPrimBranchNode*)pRecord;

    // Two empty names (length 0, capacity 15, empty inline buffer).
    *(DWORD*)((char*)node + offsetof(CPrimBranchNode, name1) + 0x14) = 0;    // size
    *(DWORD*)((char*)node + offsetof(CPrimBranchNode, name1) + 0x18) = 15;   // capacity
    *((char*)node + offsetof(CPrimBranchNode, name1) + 0x04)         = 0;    // buffer[0]
    *(DWORD*)((char*)node + offsetof(CPrimBranchNode, name2) + 0x14) = 0;
    *(DWORD*)((char*)node + offsetof(CPrimBranchNode, name2) + 0x18) = 15;
    *((char*)node + offsetof(CPrimBranchNode, name2) + 0x04)         = 0;

    // Three identity bone transforms: quaternion (0,0,0,1); the 3-float translation is left for ReadBoneRecord.
    float* xform = node->transform0;
    for (int n = 0; n < 3; ++n, xform += 7)   // original do/while (v3 from 2) runs the body three times
    {
        xform[0] = 0.0f;
        xform[1] = 0.0f;
        xform[2] = 0.0f;
        xform[3] = 1.0f;
    }

    // Child-name map head (std::_Tree sentinel) self-linked.
    int head = sub_737400(&node->childMapProxy);
    node->childMapHead = (void**)head;
    *((char*)head + 41) = 1;
    *(int*)((char*)head + 4) = head;
    *(int*)head = head;
    *(int*)((char*)head + 8) = head;
    node->childMapSize = 0;
    node->flag = 0;
    return node;
}

// 0xBFAE90
int CPrimBranch::ReadBoneRecord(int pArchive, BYTE* pRecord)
{
    CPrimBranchNode* node = (CPrimBranchNode*)pRecord;
    void* ar = (void*)pArchive;

    // Flag byte straight off the stream cursor (with a refill if the cursor is within 1 of the end).
    {
        int* cursor = *(int**)((char*)ar + 32);
        unsigned int end = *(unsigned int*)((char*)ar + 36);
        if ((unsigned int)((char*)cursor + 1) > end)
            CJArchiveFm_Refill(ar, (unsigned int)((char*)cursor + 1 - end));
        node->flag = *(BYTE*)(*(int*)((char*)ar + 32))++;
    }

    // Two names and three 7-float transforms.
    sub_A09210(&node->name1);
    sub_A09210(&node->name2);
    int a = ReadTransform(pArchive, (int)node->transform0);
    int b = ReadTransform(a, (int)node->transform1);
    ReadTransform(b, (int)node->transform2);

    // A counted list of child names appended into the record's child map.
    int* cursor = *(int**)((char*)ar + 32);
    unsigned int end = *(unsigned int*)((char*)ar + 36);
    if ((unsigned int)(cursor + 1) > end)
        CJArchiveFm_Refill(ar, (unsigned int)((char*)(cursor + 1) - end));
    int childCount = *cursor;
    *(int**)((char*)ar + 32) = cursor + 1;

    for (int i = childCount; i > 0; --i)
    {
        BYTE tmpName[12];     // throwaway std::string (ctor + read + push into the map)
        sub_A09210(tmpName);
        sub_73ABB0(&node->childMapProxy, tmpName);
    }
    return pArchive;
}

// 0xBF9FD0
int CPrimBranch::ReadTransform(int pArchive, int pTransform)
{
    void*  ar  = (void*)pArchive;
    float* dst = (float*)pTransform;

    // Seven floats read one at a time (quaternion 4 + translation 3), each with a short-read refill check.
    for (int i = 0; i < 4; ++i)
    {
        int*         cursor = *(int**)((char*)ar + 32);
        unsigned int end    = *(unsigned int*)((char*)ar + 36);
        if ((unsigned int)(cursor + 1) > end)
            CJArchiveFm_Refill(ar, (unsigned int)((char*)(cursor + 1) - end));
        dst[i] = **(float**)((char*)ar + 32);
        *(int**)((char*)ar + 32) = *(int**)((char*)ar + 32) + 1;
    }

    // The last three floats are copied as a 12-byte block (one refill check for all three).
    {
        int*         cursor = *(int**)((char*)ar + 32);
        unsigned int end    = *(unsigned int*)((char*)ar + 36);
        if ((unsigned int)((char*)cursor + 12) > end)
            CJArchiveFm_Refill(ar, (unsigned int)((char*)cursor + 12 - end));
        int* src = *(int**)((char*)ar + 32);
        ((int*)dst)[4] = src[0];
        ((int*)dst)[5] = src[1];
        ((int*)dst)[6] = src[2];
        *(int**)((char*)ar + 32) = src + 3;
    }
    return pArchive;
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
    int head = (int)record->childMapHead;
    int node = *(int*)head;                         // leftmost (begin) node
    while (node != head)
    {
        int childHandle = FindChildByName((DWORD*)owner, node + 12);   // node key (name) at +0x0C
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
        sub_738FB0(&node);                          // std::_Tree iterator advance (_Inc)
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
int CPrimBranch::InsertTreeNodeAtHead(int a1, int a2, DWORD* pKey)
{
    DWORD* node = BuyTreeNode(a2, *(int*)(a2 + 4), pKey);
    int result = sub_BFAC50(1);
    *(int*)(a2 + 4) = (int)node;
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
DWORD* CPrimBranch::InitPairImage(DWORD* pImage, int a2, int a3)
{
    pImage[0] = 0;
    pImage[1] = a2;
    pImage[0] = a3;
    return pImage;
}

// 0xBFA0C0 / 0xBFA0E0 / 0xBF9F40 (trivial "return this" emitted template bodies)
void* CPrimBranch::IdentityA(void* p, int) { return p; }
void* CPrimBranch::IdentityB(void* p, int) { return p; }
void* CPrimBranch::IdentityC(void* p, int) { return p; }
