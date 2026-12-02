#include "CPrimMtrlSet.h"
#include <string.h>   // memcpy
#include "GFXFileManager/JArchiveFm.h"   // real CJArchiveFm reader + IFileManager (OpenArchive slot 10)

// Foreign callees resolved through the sro_client coverage index (house style: named typed externs at
// their original address; the real symbols resolve at the final client link). This TU only compiles into
// the client lib. The archive reader is the ported CJArchiveFm, opened through the real
// IFileManager::OpenArchive; no local stack image / method externs.
extern char g_resourceRegistry;                                   // 0x01112FB0 resource/file-system registry
extern void* ResourceRegistry_GetSlot(void* self, int index);     // 0xBC1530 CResourceMgr::GetSlot: self[0x10+index*4]
extern void  WriteMaterialRecord(void* pArchive, void* pRecord);  // 0xBF8970 write one material record
extern "C" const char* unknown_libname_4(const char* s);          // 0x402BF0 CRT mbcs string helper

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
int CPrimMtrlSet::OnQueryName(void* pNamePath, int nContext)
{
    // Base stores pNamePath into m_name (CPrim::OnQueryName = m_name.assign(pNamePath)).
    if (!CPrim::OnQueryName(pNamePath, nContext))
        return 0;

    int loaded = 0;

    // Real CJArchiveFm (inline ctor: no file manager, no handle, read position 0, end at the buffer end).
    CJArchiveFm ar;

    IFileManager* fm = (IFileManager*)ResourceRegistry_GetSlot(&g_resourceRegistry, 0);
    const char* path = ((LString*)pNamePath)->c_str();

    if (fm->OpenArchive(&ar, path, 0x80000000 /*GENERIC_READ*/, 0) && CheckFileSignature(&ar))
    {
        int count = 0;
        ar.ReadValue(count);                                         // one 4-byte material count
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

    ar.Flush();            // flush, then the stack object's destructor flushes again and closes the file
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
    CJArchiveFm ar;

    IFileManager* fm = (IFileManager*)ResourceRegistry_GetSlot(&g_resourceRegistry, 0);
    const char* path = m_name.c_str();

    int result;
    if (fm->OpenArchive(&ar, path, 0x40000000 /*GENERIC_WRITE*/, 0))
    {
        char header[12];
        memcpy(header, "JMXVBMT 0102", sizeof(header));
        ar.Write(header, sizeof(header));

        int count = (int)m_elements.size();
        ar.Write((const char*)&count, sizeof(count));

        for (LVector<int>::Type::iterator it = m_elements.begin(); it != m_elements.end(); ++it)
            WriteMaterialRecord(&ar, (void*)(*it + 16));            // each material's record block (+0x10)

        result = 1;
    }
    else
    {
        // Dev builds pop BSAssertDialog("Material File[%s] Open Failed."); suppressed in retail.
        result = 0;
    }

    ar.Flush();            // flush, then the stack object's destructor flushes again and closes the file
    return result;
}
