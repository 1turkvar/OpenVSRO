#include "CPrimTexture.h"
#include "GFXFileManager/FileManager.h"   // IFileManager (the packed resource file manager)
#include "BSLib/PoolStl.h"                // LString (the name path is a pooled std::string)

// Foreign callees resolved through the sro_client coverage index (named typed externs at their original
// address; real symbols resolve at the final client link). Compiles into the client lib only.
extern int   TextureFormatBlockSize(int d3dFormat);               // 0xC1C940 bytes per format block (8/16/32/-1)
extern void  Vector3Normalize(float* pOut, const float* pIn);     // 0xAA2B2F normalize a 3-float vector
extern int   ResMgr_IsPacked(void* pRegistry);                    // 0xBC1120 registry[0x1B4] : packed file system?
extern void* ResourceRegistry_GetSlot(void* self, int index);     // 0xBC1530 CResourceMgr::GetSlot: self[0x10+index*4]

// Globals (named file-scope, address in the comment; never raw g_dword_XXXX in code).
extern char  g_resourceRegistry;   // 0x01112FB0 resource/file-system registry
extern void* g_d3dDevice;          // 0x01112428 IDirect3DDevice9*
extern int   g_textureTag;         // 0x0111318C shared texture-cache tag

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xC1C9F0
CPrimTexture::CPrimTexture()
{
    // CPrim::CPrim ran first; m_runtime (a real member) self-constructs and registers with the
    // texture loading manager.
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
    m_runtime.ResetTexture();
}

// 0xC1CFB0 (scalar-deleting thunk 0xC1D460, compiler re-emitted)
CPrimTexture::~CPrimTexture()
{
    ClearElements();                 // clears base + resets the runtime
    // m_runtime destroys itself (unregister + free) as a member; CPrim::~CPrim runs after.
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

    if (ResMgr_IsPacked(&g_resourceRegistry))
    {
        IFileManager* fm = (IFileManager*)ResourceRegistry_GetSlot(&g_resourceRegistry, 0);
        m_runtime.LoadFromFileSync(fm, *(const LString*)pNamePath, TRUE);
    }
    else
    {
        // Loose path: queue an async load through the primary resource file-manager slot (index 0).
        m_runtime.RequestLoad(0, *(const LString*)pNamePath, TRUE);
    }

    // Query the loaded device texture.
    if (m_runtime.GetTexture())
    {
        void* tex = m_runtime.GetTexture();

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
        m_runtime.SetLOD(g_textureTag);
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

    m_runtime.ReplaceTexture((IDirect3DTexture9*)created, 0);
    m_runtime.SetLOD(g_textureTag);
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Normal-map generation
// ------------------------------------------------------------------------------------------------

// 0xC1D1E0
int CPrimTexture::BuildNormalMap()
{
    void* tex = m_runtime.GetTexture();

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
