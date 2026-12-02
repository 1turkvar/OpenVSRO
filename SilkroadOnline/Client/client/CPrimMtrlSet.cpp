#include "CPrimMtrlSet.h"
#include <string.h>   // memcpy

// Foreign callees resolved through the sro_client coverage index (house style: named typed externs at
// their original address; the real symbols resolve at the final client link). This TU only compiles into
// the client lib.
extern char g_resourceRegistry;                                   // 0x01112FB0 resource/file-system registry
extern void* ResourceRegistry_GetSlot(void* self, int index);     // 0xBC1530 CResourceMgr::GetSlot: self[0x10+index*4]
extern void  CJArchiveFm_ReadInt(void* pArchive, int* pOut);      // 0x410F50 read one 4-byte int (CJArchiveFm::Read inlined)
extern void  CJArchiveFm_Write(void* pArchive, const void* pBuf, unsigned int nLen); // 0x40EE60 CJArchiveFm::Write
extern void  CJArchiveFm_Flush(void* pArchive);                   // 0x40EEC0 CJArchiveFm::Flush
extern void  CJArchiveFm_Destruct(void* pArchive);                // 0x425D70 CJArchiveFm::~CJArchiveFm
extern void  WriteMaterialRecord(void* pArchive, void* pRecord);  // 0xBF8970 write one material record
extern char  CJArchiveFm_vftable;                                 // ??_7CJArchiveFm@@6B@ 0x00DD2BEC
extern "C" const char* unknown_libname_4(const char* s);          // 0x402BF0 CRT mbcs string helper

namespace {

// Stack image of the CJArchiveFm reader/writer. Only construction and the hand-off to OpenArchive /
// CheckFileSignature / Read / Write are done here; the cursor/buffer fields are managed by those calls.
struct JArchive
{
    void*  vftable;        // +0x00
    void*  manager;        // +0x04  owning IFileManager (0 until opened)
    HANDLE handle;         // +0x08  open file handle (-1 until opened)
    BYTE   _managed[0x1C]; // +0x0C..+0x27  flags/cursor/end/buffer owned by OpenArchive & CJArchiveFm::Read
};

// Open the archive-reader buffer image to the empty, not-yet-opened state the original builds inline.
void InitArchive(JArchive* ar)
{
    ar->vftable = &CJArchiveFm_vftable;
    ar->manager = 0;
    ar->handle  = (HANDLE)-1;
    memset(ar->_managed, 0, sizeof(ar->_managed));
}

// IFileManager vtable slot 10: BOOL OpenArchive(CJArchiveFm*, const char* name, DWORD access, DWORD extra).
int OpenArchive(void* pFileManager, JArchive* ar, const char* path, DWORD access)
{
    typedef int (__thiscall* FnOpenArchive)(void*, JArchive*, const char*, DWORD, int);
    return ((FnOpenArchive)(*(void***)pFileManager)[10])(pFileManager, ar, path, access, 0);
}

} // namespace

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xBF82C0
CPrimMtrlSet::CPrimMtrlSet()
{
    // CPrim::CPrim already ran (base ctor). Select the "JMXVBMT" format so CheckFileSignature binds the
    // .bmt magic/version instead of the base's 0xFFFF "no format" default.
    m_formatType = 0;
}

// 0xBF82E0 (scalar-deleting thunk 0xBF8500, compiler re-emitted)
CPrimMtrlSet::~CPrimMtrlSet()
{
    // Release every child material, then CPrim::~CPrim frees m_elements/m_name. The original reinstalls
    // the CPrimMtrlSet vftable at entry (compiler-emitted base-dtor sequence) and calls ClearElements.
    ClearElements();
}

// ------------------------------------------------------------------------------------------------
// Load (vtable slot 1)
// ------------------------------------------------------------------------------------------------

// 0xBF9950
int CPrimMtrlSet::OnQueryName(void* pNamePath, int a3)
{
    // Base stores pNamePath into m_name (CPrim::OnQueryName = m_name.assign(pNamePath)).
    if (!CPrim::OnQueryName(pNamePath, a3))
        return 0;

    int loaded = 0;

    JArchive ar;
    InitArchive(&ar);

    void* fm = ResourceRegistry_GetSlot(&g_resourceRegistry, 0);     // the IFileManager
    const char* path = ((LString*)pNamePath)->c_str();

    if (OpenArchive(fm, &ar, path, 0x80000000 /*GENERIC_READ*/) && CheckFileSignature(&ar))
    {
        int count = 0;
        CJArchiveFm_ReadInt(&ar, &count);
        m_elements.resize(count, 0);                                 // reserve one slot per material

        if (count <= 0)
        {
            loaded = 1;
        }
        else
        {
            for (int i = 0; i < count; ++i)
            {
                void* mat = (void*)CPrim::CreatePrimByFormat(0, 0);  // new CPrimMtrl (format 0)
                typedef int (__thiscall* FnChildLoad)(void*, void*, void*);
                if (!((FnChildLoad)(*(void***)mat)[1])(mat, &ar, this))   // child->OnQueryName(archive, this)
                {
                    CPrim::ReleaseElement((int)mat);
                    break;
                }
                m_elements[i] = (int)mat;
                if (i + 1 >= count)
                {
                    loaded = 1;
                    break;
                }
            }
        }
    }

    CJArchiveFm_Flush(&ar);
    CJArchiveFm_Destruct(&ar);
    return loaded;
}

// ------------------------------------------------------------------------------------------------
// Queries
// ------------------------------------------------------------------------------------------------

// 0xBF8D60
int CPrimMtrlSet::FindMaterialIndex(const char* pszName)
{
    // Linear scan; each child material exposes its name string through its vtable slot 2. The original's
    // checked-iterator (secure SCL) asserts are debug-only and dropped.
    int index = 0;
    for (LVector<int>::Type::iterator it = m_elements.begin(); it != m_elements.end(); ++it, ++index)
    {
        void* mat = (void*)*it;
        typedef void* (__thiscall* FnGetNameString)(void*);
        LString* matName = (LString*)((FnGetNameString)(*(void***)mat)[2])(mat);
        if (!_stricmp(matName->c_str(), unknown_libname_4(pszName)))
            return index;
    }
    return -1;
}

// ------------------------------------------------------------------------------------------------
// Save (0xBF8AD0) - dead in retail (no callers), retained for completeness.
// ------------------------------------------------------------------------------------------------

// 0xBF8AD0
int CPrimMtrlSet::Save()
{
    JArchive ar;
    InitArchive(&ar);

    void* fm = ResourceRegistry_GetSlot(&g_resourceRegistry, 0);
    const char* path = m_name.c_str();

    int result;
    if (OpenArchive(fm, &ar, path, 0x40000000 /*GENERIC_WRITE*/))
    {
        char header[12];
        memcpy(header, "JMXVBMT 0102", sizeof(header));
        CJArchiveFm_Write(&ar, header, sizeof(header));

        int count = (int)m_elements.size();
        CJArchiveFm_Write(&ar, &count, sizeof(count));

        for (LVector<int>::Type::iterator it = m_elements.begin(); it != m_elements.end(); ++it)
            WriteMaterialRecord(&ar, (void*)(*it + 16));            // each material's record block (+0x10)

        result = 1;
    }
    else
    {
        // Dev builds pop BSAssertDialog("Material File[%s] Open Failed."); suppressed in retail.
        result = 0;
    }

    CJArchiveFm_Flush(&ar);
    CJArchiveFm_Destruct(&ar);
    return result;
}
