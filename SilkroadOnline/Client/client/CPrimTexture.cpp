#include "CPrimTexture.h"
#include <string.h>   // strlen

// Foreign callees resolved through the sro_client coverage index (named typed externs at their original
// address; real symbols resolve at the final client link). Compiles into the client lib only.
extern void* CTextureRuntime_Construct(void* pRuntime);           // 0xB8B080 CTextureRuntime::CTextureRuntime
extern void  CTextureRuntime_Reset(void* pRuntime);               // 0xB8B100 CTextureRuntime::ResetTexture
extern void  CTextureRuntime_Destruct(void* pRuntime);            // 0xB8B300 CTextureRuntime::~CTextureRuntime
extern int   TextureRuntime_RequestLoad(void* pRuntime, const char* pName, int nReserved, int flag); // 0xB8B140
extern void  TextureRuntime_SetTag(void* pRuntime, int tag);      // 0xB87510 set loader tag + notify
extern int   TextureState_IsLoaded(void* pRuntime);               // 0xB875E0 state == 2
extern int   TextureState_IsLoading(void* pRuntime);              // 0xB87610 state == 1
extern void* TextureMgr_GetContext(void* pManager);               // 0xB87690 interlocked read of manager[0]
extern int   LoadTextureFile(int ctx, int fm, int pName, int flag, int pTarget); // 0xB8C740 open+create from JMXVXVI
extern void  AssignRuntimeName(void* pString, const char* src, size_t len);      // 0x410410 basic_string::assign
extern int   TextureFormatBlockSize(int d3dFormat);               // 0xC1C940 bytes per format block (8/16/32/-1)
extern void  Vector3Normalize(float* pOut, const float* pIn);     // 0xAA2B2F normalize a 3-float vector
extern int   ResMgr_IsPacked(void* pRegistry);                    // 0xBC1120 registry[0x1B4] : packed file system?
extern void* ResourceRegistry_GetSlot(void* self, int index);     // 0xBC1530 CResourceMgr::GetSlot: self[0x10+index*4]

// Globals (named file-scope, address in the comment; never raw g_dword_XXXX in code).
extern char  g_resourceRegistry;   // 0x01112FB0 resource/file-system registry
extern void* g_textureManager;     // 0x0110F5E8 shared texture manager
extern void* g_d3dDevice;          // 0x01112428 IDirect3DDevice9*
extern int   g_textureTag;         // 0x0111318C shared texture-cache tag

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xC1C9F0
CPrimTexture::CPrimTexture()
{
    // CPrim::CPrim ran first. m_runtime is foreign (POD here) -> construct it explicitly.
    CTextureRuntime_Construct(&m_runtime);
    m_width     = 0;
    m_height    = 0;
    m_blockSize = 0;
    m_mipLevels = 1;
    m_format    = 0;
    m_state     = 0;
    m_formatType = 4;   // texture format selector
}

// 0xC1CA70 (vtable slot 2)
void CPrimTexture::ClearElements()
{
    CPrim::ClearElements();          // release base child handles
    CTextureRuntime_Reset(&m_runtime);
}

// 0xC1CFB0 (scalar-deleting thunk 0xC1D460, compiler re-emitted)
CPrimTexture::~CPrimTexture()
{
    ClearElements();                 // clears base + resets the runtime
    CTextureRuntime_Destruct(&m_runtime);
    // CPrim::~CPrim runs next (compiler-emitted base-dtor sequence).
}

// ------------------------------------------------------------------------------------------------
// Load (vtable slot 1)
// ------------------------------------------------------------------------------------------------

// 0xC1D020
int CPrimTexture::OnQueryName(void* pNamePath, int nContext)
{
    // Base stores the path into CPrim::m_name.
    if (!CPrim::OnQueryName(pNamePath, nContext))
        return 0;

    CTextureRuntime* rt = &m_runtime;

    if (ResMgr_IsPacked(&g_resourceRegistry))
    {
        void* fm = ResourceRegistry_GetSlot(&g_resourceRegistry, 0);
        RequestTextureSync(rt, rt, fm, pNamePath, 1);
    }
    else
    {
        RequestTextureAsync(rt, pNamePath, 1);
    }

    // Query the loaded device texture (runtime vtable slot 2).
    typedef void* (__thiscall* FnGetTexture)(void*);
    if (((FnGetTexture)(*(void***)rt)[2])(rt))
    {
        void* tex = ((FnGetTexture)(*(void***)rt)[2])(rt);

        // IDirect3DTexture9 wrapper: slot 17 fills a D3DSURFACE_DESC-like 8-dword block.
        DWORD desc[8] = {0};
        typedef void (__thiscall* FnGetLevelDesc)(void*, int, DWORD*);
        ((FnGetLevelDesc)(*(void***)tex)[17])(tex, 0, desc);

        int width  = (int)desc[6];
        int height = (int)desc[7];
        int format = (int)desc[0];

        int mipLevels;
        if (!ComputeMipLevels(width, height, &mipLevels))
            return 0;

        m_width     = width;
        m_height    = height;
        m_format    = format;
        m_blockSize = TextureFormatBlockSize(format);
        m_mipLevels = 1;
        TextureRuntime_SetTag(rt, g_textureTag);
    }
    return 1;
}

// 0xC1D100
int CPrimTexture::LoadFromParams(int width, int height, int format, int levels)
{
    int fmt = (format == 20) ? 22 : format;   // adjust the one aliased format the original remaps

    void* created = 0;
    void* dev = g_d3dDevice;
    // IDirect3DDevice9::CreateTexture (vtable slot 23): (Width, Height, Levels, Usage, Format, Pool, ppTex, pShared)
    typedef long (__stdcall* FnCreateTexture)(void*, int, int, int, int, int, int, void**, void*);
    if (((FnCreateTexture)(*(void***)dev)[23])(dev, width, height, levels, 0, fmt, 1 /*D3DPOOL_MANAGED*/, &created, 0) < 0)
        return 0;

    m_width     = width;
    m_height    = height;
    m_blockSize = TextureFormatBlockSize(fmt);
    m_format    = fmt;
    m_mipLevels = levels;

    CTextureRuntime* rt = &m_runtime;
    typedef void (__thiscall* FnSetTexture)(void*, void*, int);
    ((FnSetTexture)(*(void***)rt)[1])(rt, created, 0);

    TextureRuntime_SetTag(rt, g_textureTag);
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Normal-map generation
// ------------------------------------------------------------------------------------------------

// 0xC1D1E0
int CPrimTexture::BuildNormalMap()
{
    CTextureRuntime* rt = &m_runtime;

    typedef void* (__thiscall* FnGetTexture)(void*);
    void* tex = ((FnGetTexture)(*(void***)rt)[2])(rt);

    DWORD desc[8];
    typedef void (__thiscall* FnGetLevelDesc)(void*, int, DWORD*);
    ((FnGetLevelDesc)(*(void***)tex)[17])(tex, 0, desc);

    // IDirect3DTexture9::LockRect (slot 19) -> {pitch, pBits}; non-zero return means it could not lock.
    int locked[2] = {0, 0};
    typedef long (__thiscall* FnLockRect)(void*, int, int*, void*, int);
    if (((FnLockRect)(*(void***)tex)[19])(tex, 0, locked, 0, 0))
        return 0;

    int   pitch = locked[0];
    BYTE* pBits = (BYTE*)locked[1];
    unsigned width  = desc[6];
    unsigned height = desc[7];
    const int pitchTexels = pitch >> 2;

    for (unsigned row = 0; row < height; ++row)
    {
        BYTE* texel = pBits + (size_t)row * pitch;
        for (unsigned col = 0; col < width; ++col, texel += 4)
        {
            // Height samples from the current texel, its right neighbour and its bottom neighbour
            // (channel 2 of each). Byte-level texel access is inherent to the pixel math.
            double hCenter = (double)texel[2] / 255.0;
            double hRight  = (double)texel[6] / 255.0;                      // +1 texel across
            double hDown   = (double)texel[4 * pitchTexels + 2] / 255.0;    // +1 row down

            // Tangent edges (1,0,dRight) and (0,1,dDown); surface normal = cross(edgeRight, edgeDown).
            float ax = 1.0f, ay = 0.0f, az = (float)(hRight - hCenter);
            float bx = 0.0f, by = 1.0f, bz = (float)(hDown  - hCenter);

            float normal[3];
            normal[0] = ay * bz - az * by;
            normal[1] = az * bx - ax * bz;
            normal[2] = ax * by - ay * bx;

            Vector3Normalize(normal, normal);
            *(DWORD*)texel = (DWORD)PackNormalColor(normal, (float)hCenter);
        }
    }

    // IDirect3DTexture9::UnlockRect (slot 20).
    typedef long (__thiscall* FnUnlockRect)(void*, int);
    ((FnUnlockRect)(*(void***)tex)[20])(tex, 0);

    m_state = 2;
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Size / format helpers
// ------------------------------------------------------------------------------------------------

// 0xC1CC40
int CPrimTexture::ComputeMipLevels(int width, int height, int* pOut)
{
    // Both dimensions must be powers of two. Level count = max(log2 width, log2 height) + 1.
    int widthLevels = 1;
    for (int w = width; (w & 1) == 0; w >>= 1)
        ++widthLevels;

    int heightLevels = 1;
    if ((height & 1) == 0)
    {
        int h = height;
        do { h >>= 1; ++heightLevels; } while ((h & 1) == 0);
    }

    // After the shifts the reduced value is 1 iff the dimension was a power of two.
    int wReduced = width;  while ((wReduced & 1) == 0) wReduced >>= 1;
    int hReduced = height; while ((hReduced & 1) == 0) hReduced >>= 1;
    if (wReduced == 1 && hReduced == 1)
    {
        *pOut = (widthLevels > heightLevels) ? widthLevels : heightLevels;
        return 1;
    }
    // Dev builds pop BSAssertDialog("Texture Size Error. [%d x %d]"); suppressed in retail.
    return 0;
}

// 0xC1CCC0
int CPrimTexture::PackNormalColor(const float* normal, float height)
{
    // Round-to-nearest (matches the original's fistp with the control word forced to 0xC00).
    return (int)(__int64)(127.0 * normal[2] + 128.0)
         + (((unsigned int)(__int64)(normal[1] * 127.0 + 128.0)
            + (((unsigned int)(__int64)(normal[0] * 127.0 + 128.0)
               - ((unsigned int)(__int64)(height * -255.0) << 8)) << 8)) << 8);
}

// ------------------------------------------------------------------------------------------------
// Texture request helpers (operate on the CTextureRuntime)
// ------------------------------------------------------------------------------------------------

// 0xB88CB0
int CPrimTexture::RequestTextureSync(CTextureRuntime* rt, void* pTarget, void* pFileManager,
                                     void* pName, int flag)
{
    if (TextureState_IsLoaded(rt) || TextureState_IsLoading(rt))
        return 0;   // already loaded / loading

    void* ctx = TextureMgr_GetContext(g_textureManager);
    int created = LoadTextureFile((int)ctx, (int)pFileManager, (int)pName, flag, (int)pTarget);
    if (!created)
        return created;

    EnterCriticalSection(&rt->cs);
    // The created source object is notified of the bind tag through its vtable slot 11.
    typedef void (__stdcall* FnOnBind)(void*, int);
    ((FnOnBind)(*(void***)created)[11])((void*)created, rt->param);
    rt->resAgent = pFileManager;
    rt->_w10     = 0;
    {
        const char* name = ((LString*)pName)->c_str();
        AssignRuntimeName(&rt->nameString, name, strlen(name));
    }
    rt->flag = (BYTE)(flag != 0);
    LeaveCriticalSection(&rt->cs);

    rt->pLoader = (void*)created;
    InterlockedExchange(&rt->state, 2);
    return 1;
}

// 0xB8B200
int CPrimTexture::RequestTextureAsync(void* pRuntime, void* pName, int flag)
{
    // Forward the source path to CTextureRuntime::RequestLoad (the loose-file path).
    const char* path = ((LString*)pName)->c_str();
    return TextureRuntime_RequestLoad(pRuntime, path, 0, flag);
}

// ------------------------------------------------------------------------------------------------
// Misc
// ------------------------------------------------------------------------------------------------

// 0xC1CE70
int CPrimTexture::QueryReady(int /*a1*/)
{
    return 1;
}

// 0xC1CFA0
int CPrimTexture::GetField0x1DC(void* pOwner)
{
    // Owner type unresolved and the offset is outside CPrimTexture; raw access retained for coverage.
    return *(const int*)((const char*)pOwner + 0x1DC);
}
