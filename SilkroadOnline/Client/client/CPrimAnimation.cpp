#include "CPrimAnimation.h"
#include "CGlobalObj.h"   // g_GlobalObj (0x01112FB0): file manager 0
#include <string.h>   // memcpy / memset
#include "GFXFileManager/JArchiveFm.h"   // real CJArchiveFm reader + IFileManager (OpenArchive slot 10)

// Foreign callees resolved through the sro_client coverage index (named typed externs at their original
// address; real symbols resolve at the final client link). Compiles into the client lib only. The archive
// reader is the ported CJArchiveFm, opened through the real IFileManager::OpenArchive.
extern void* Animation_Construct(void* pAnimation);                 // 0xC00D90 Animation::Animation
extern void  Animation_Destruct(void* pAnimation);                  // 0xC01550 Animation::~Animation
extern int   ValidateAnimationFileHeader(void* pArchive, void* pHeaderBuf20); // 0xBFCFB0
extern void  ReadAnimationData(void* pArchive, void* pAnimation);   // 0xC01CA0 read the .ban body into Animation
extern void* AnimKeyList_Insert(void* pList, void* pOutIter, void* pSeed); // 0x452230 std::list::insert (foreign fill of the node value)

namespace {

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
int CPrimAnimation::OnQueryName(void* pNamePath, int nContext)
{
    // Base stores the path into CPrim::m_name; we additionally keep a local copy and reset the load flag.
    if (!CPrim::OnQueryName(pNamePath, nContext))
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

    CJArchiveFm ar;

    IFileManager* fm = (IFileManager*)pFileManager;
    const char* path = ((LString*)pPath)->c_str();

    if (fm->OpenArchive(&ar, path, 0x80000000 /*GENERIC_READ*/, 0)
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
    ar.Flush();            // flush, then the stack object's destructor flushes again and closes the file
    return result;
}

// 0xC02050
int CPrimAnimation::IsResourceReady()
{
    if (m_loaded)
        return 1;
    if (m_name2.empty())
        return 0;
    return Load(g_GlobalObj.GetFileManager(0), &m_name2);
}
