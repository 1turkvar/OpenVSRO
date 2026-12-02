#include "CPrimAnimation.h"
#include <string.h>   // memcpy / memset

// Foreign callees resolved through the sro_client coverage index (named typed externs at their original
// address; real symbols resolve at the final client link). Compiles into the client lib only.
extern void* Animation_Construct(void* pAnimation);                 // 0xC00D90 Animation::Animation
extern void  Animation_Destruct(void* pAnimation);                  // 0xC01550 Animation::~Animation
extern int   ValidateAnimationFileHeader(void* pArchive, void* pHeaderBuf20); // 0xBFCFB0
extern void  ReadAnimationData(void* pArchive, void* pAnimation);   // 0xC01CA0 read the .ban body into Animation
extern void* AnimKeyList_Insert(void* pList, void* pOutIter, void* pSeed); // 0x452230 std::list::insert
extern void  CJArchiveFm_Flush(void* pArchive);                     // 0x40EEC0 CJArchiveFm::Flush
extern void  CJArchiveFm_Destruct(void* pArchive);                  // 0x425D70 CJArchiveFm::~CJArchiveFm
extern char  CJArchiveFm_vftable;                                   // ??_7CJArchiveFm@@6B@ 0x00DD2BEC

namespace {

// Stack image of the CJArchiveFm reader (see CPrimMtrlSet.cpp for the full rationale).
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

// IFileManager vtable slot 10: BOOL OpenArchive(CJArchiveFm*, const char* name, DWORD access, DWORD extra).
int OpenArchive(void* pFileManager, JArchive* ar, const char* path, DWORD access)
{
    typedef int (__thiscall* FnOpenArchive)(void*, JArchive*, const char*, DWORD, int);
    return ((FnOpenArchive)(*(void***)pFileManager)[10])(pFileManager, ar, path, access, 0);
}

// 8-byte seed the insert helper expands into a 16-byte AnimKeyRef node value.
struct AnimKeySeed { int boneHandle; int index; };

} // namespace

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xC01950
CPrimAnimation::CPrimAnimation()
{
    // CPrim::CPrim ran first; m_name2 and m_animKeys are default-constructed by the compiler. Only the
    // foreign Animation sub-object (POD here) and the two scalars remain. (The original constructs the
    // Animation sub-object before the name string / list; the order is independent, so it is immaterial.)
    Animation_Construct(&m_animation);
    m_loaded = 0;
    m_formatType = 3;   // "JMXVBAN" format selector for CheckFileSignature
}

// 0xC01A00 (scalar-deleting thunk 0xC01AE0, compiler re-emitted)
CPrimAnimation::~CPrimAnimation()
{
    // Release the base child handles, then tear down the foreign Animation sub-object. m_animKeys and
    // m_name2 are destroyed by the compiler afterwards (reverse member order), then CPrim::~CPrim.
    CPrim::ClearElements();
    Animation_Destruct(&m_animation);
}

// ------------------------------------------------------------------------------------------------
// OnQueryName (vtable slot 1)
// ------------------------------------------------------------------------------------------------

// 0xBFF080
int CPrimAnimation::OnQueryName(void* pNamePath, int a3)
{
    // Base stores the path into CPrim::m_name; we additionally keep a local copy and reset the load flag.
    if (!CPrim::OnQueryName(pNamePath, a3))
        return 0;
    m_loaded = 0;
    m_name2 = *(LString*)pNamePath;
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Load
// ------------------------------------------------------------------------------------------------

// 0xC01E20
int CPrimAnimation::Load(void* pFileManager, void* pPath)
{
    if (m_loaded)
        return 1;

    char header[20];
    memset(header, 0, sizeof(header));
    memcpy(header, "JMXVBAN 0102", 12);   // prefill (overwritten by the header read inside the validator)

    JArchive ar;
    InitArchive(&ar);

    const char* path = ((LString*)pPath)->c_str();

    if (OpenArchive(pFileManager, &ar, path, 0x80000000 /*GENERIC_READ*/)
        && ValidateAnimationFileHeader(&ar, header))
    {
        ReadAnimationData(&ar, &m_animation);

        int index = 0;
        for (int* bone = m_animation.boneFirst; bone != m_animation.boneLast; ++bone, ++index)
        {
            AnimKeySeed seed = { *bone, index };
            BYTE outIter[12];                           // std::list<AnimKeyRef>::iterator (discarded)
            AnimKeyList_Insert(&m_animKeys, outIter, &seed);
        }
        m_loaded = 1;
    }

    int result = m_loaded;
    CJArchiveFm_Flush(&ar);
    CJArchiveFm_Destruct(&ar);
    return result;
}
