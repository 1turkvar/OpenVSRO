#include "CRTModEnvMap.h"
#include "CBufRender.h"   // IGfxDevice + the render-device global g_pGfxDevice_1112428 (0x1112428)

// ---- cached render-state setters on the device wrapper (the global at 0x1112428) --------------------
// These free helpers each compare the requested value against a per-slot cache inside the wrapper and
// only touch the D3D device when it changed. Declared the same way the rest of the client does (extern
// __thiscall pointers at their addresses); the wrapper "this" is &g_pGfxDevice_1112428.
extern int (__thiscall* CachedRenderStateSet)(void* wrapper, int state, int value);                    // 0x471360
extern int (__thiscall* CachedTextureStageStateSet)(void* wrapper, int stage, int type, int value);    // 0x470010
extern int (__thiscall* CachedSamplerStateSet)(void* wrapper, int index, int value);                   // 0x4702D0

// Module globals this modifier reads (addresses in comments; named, not raw g_dword_).
extern int g_rtModRenderEnabled_1113144;   // 0x1113144  master enable for the env/bump render passes
extern int g_defaultColor_1113190;         // 0x1113190  default ARGB used when no color source is present

// Foreign render context object (0x1112FB0). 0xBC1030 returns its +0x20 texture resolver; only that
// field is modeled here.
struct RenderTextureResolverVtbl
{
    void* _slots[9];                                             // slots 0..8
    int (__thiscall* ResolveStage)(void* self, int handle);     // slot 9 (+0x24)
};
struct RenderTextureResolver { RenderTextureResolverVtbl* vtbl; };
struct RenderContextView
{
    BYTE                    _r00[0x20];
    RenderTextureResolver*  pResolver;    // +0x20  (returned by 0xBC1030)
};
extern RenderContextView g_renderContext_1112FB0;   // 0x1112FB0

// The animated mesh/material subobject m_field04 points to. Only the fields the passes touch are modeled.
struct EnvMapMeshView
{
    BYTE  _r00[0x14];
    int   id;              // +0x14  matched against the render-pass id
    BYTE  _r18[0x04];
    BYTE  flags1C;         // +0x1C  bit0 selects direct vs. callback path, bit1 enables alpha states
    BYTE  _r1D[0x07];
    int   textureHandle;   // +0x24  (-1 => no texture-factor source)
    BYTE  _r28[0x04];
    int   applySelector;   // +0x2C  picks m_pApply[0|1]
    int   colorFactor;     // +0x30  packed ARGB / factor written to the stages
};
C_ASSERT(offsetof(EnvMapMeshView, id) == 0x14);
C_ASSERT(offsetof(EnvMapMeshView, flags1C) == 0x1C);
C_ASSERT(offsetof(EnvMapMeshView, textureHandle) == 0x24);
C_ASSERT(offsetof(EnvMapMeshView, applySelector) == 0x2C);
C_ASSERT(offsetof(EnvMapMeshView, colorFactor) == 0x30);

// The context object m_context08 points to (the same object whose +0x7C compareValue the base tests).
struct EnvMapColorSourceView
{
    BYTE  _r00[0x14];
    float f14;    // +0x14
    float f18;    // +0x18  (alpha)
};
struct EnvMapContextView
{
    BYTE  _r00[0x4C];
    int   signature4C;                       // +0x4C  must equal 0xFF000000 to render
    BYTE  _r50[0x1E4 - 0x50];
    const EnvMapColorSourceView* pColorSource;   // +0x1E4  float color source (or null)
};
C_ASSERT(offsetof(EnvMapContextView, signature4C) == 0x4C);
C_ASSERT(offsetof(EnvMapContextView, pColorSource) == 0x1E4);

// 0xC83A90
CRTModEnvMap::CRTModEnvMap()
{
    // CRTMod::CRTMod ran first; the compiler installs the CRTModEnvMap vftable.
    m_pApply[0] = &CRTModEnvMap::ApplyPass0;
    m_pApply[1] = &CRTModEnvMap::ApplyPass1;
    m_field18   = 3;    // mod-type id
    m_passToken = 1;
}

// 0xC833A0 (real dtor; scalar-deleting thunk 0xC833D0 is compiler-generated).
CRTModEnvMap::~CRTModEnvMap() {}

// 0xC83690 (vslot 4)
int CRTModEnvMap::Reserved04(int id, int /*param2*/, int* pStateFlags)
{
    int result = *pStateFlags;
    if ((result & 0x10000) != 0)
        return result;

    *pStateFlags = result | 0x60000000;

    void* wrapper = &g_pGfxDevice_1112428;
    const EnvMapMeshView* pMesh = reinterpret_cast<const EnvMapMeshView*>(m_field04);
    if ((pMesh->flags1C & 2) != 0)
    {
        CachedRenderStateSet(wrapper, 15, 1);
        CachedRenderStateSet(wrapper, 25, 7);
        CachedRenderStateSet(wrapper, 24, 1);
    }
    else
    {
        CachedRenderStateSet(wrapper, 15, 0);
    }

    result = MeetsContextThreshold();
    if (!result)
        return result;
    if (!g_rtModRenderEnabled_1113144)
        return result;

    const EnvMapContextView* pCtx = reinterpret_cast<const EnvMapContextView*>(m_context08);
    result = static_cast<int>(m_context08);   // original leaves the context pointer in the result register
    if (pCtx->signature4C != static_cast<int>(0xFF000000) || pMesh->id != id)
        return result;

    *pStateFlags |= 0x1000000;
    bool directPath = (pMesh->flags1C & 1) == 0;
    m_passToken = 0;
    if (directPath)
    {
        *pStateFlags |= 0x90000000;
        m_pApply[pMesh->applySelector](this);
    }
    else
    {
        *pStateFlags |= 0x80000000;
        const EnvMapColorSourceView* pColor = pCtx->pColorSource;
        if (pColor)
        {
            // Pack the float color source into the 0xFFrrggbb texture factor exactly as the original x87
            // code does (alpha forced to 0xFF via the | 0xFFFFFF00 term).
            int alpha = static_cast<int>(pColor->f18 * 255.0);
            int packed = static_cast<unsigned char>(alpha)
                       | (((static_cast<unsigned char>(alpha)
                          | ((static_cast<int>(255.0 * pColor->f14) | 0xFFFFFF00) << 8)) << 8));
            CachedRenderStateSet(wrapper, 60, packed);
        }
        else
        {
            CachedRenderStateSet(wrapper, 60, g_defaultColor_1113190);
        }
        CachedTextureStageStateSet(wrapper, 0, 1, 4);
        CachedTextureStageStateSet(wrapper, 0, 2, 2);
        CachedTextureStageStateSet(wrapper, 0, 3, 3);
        CachedTextureStageStateSet(wrapper, 0, 4, 2);
        CachedTextureStageStateSet(wrapper, 0, 5, 2);
        CachedTextureStageStateSet(wrapper, 1, 1, 18);
        CachedTextureStageStateSet(wrapper, 1, 2, 2);
        CachedTextureStageStateSet(wrapper, 1, 3, 1);
        CachedTextureStageStateSet(wrapper, 1, 4, 2);
        CachedTextureStageStateSet(wrapper, 1, 5, 2);
        CachedSamplerStateSet(wrapper, 2, 0);
        CachedTextureStageStateSet(wrapper, 2, 1, 5);
        CachedTextureStageStateSet(wrapper, 2, 2, 0);
        CachedTextureStageStateSet(wrapper, 2, 3, 1);
    }

    if (pMesh->textureHandle == -1)
        return CachedSamplerStateSet(wrapper, m_passToken, 0);

    RenderTextureResolver* pResolver = g_renderContext_1112FB0.pResolver;   // 0xBC1030
    int texStage = pResolver->vtbl->ResolveStage(pResolver, pMesh->textureHandle);
    return CachedSamplerStateSet(wrapper, m_passToken, texStage);
}

// 0xC83910 (vslot 5)
int CRTModEnvMap::Reserved05(int id, int* pStateFlags)
{
    int result = reinterpret_cast<int>(pStateFlags);
    if ((*pStateFlags & 0x10000) != 0)
        return result;

    void* wrapper = &g_pGfxDevice_1112428;
    const EnvMapMeshView* pMesh = reinterpret_cast<const EnvMapMeshView*>(m_field04);
    if ((pMesh->flags1C & 2) != 0)
    {
        CachedRenderStateSet(wrapper, 15, 0);
        CachedRenderStateSet(wrapper, 24, 128);
    }

    result = MeetsContextThreshold();
    if (result && g_rtModRenderEnabled_1113144
        && reinterpret_cast<const EnvMapContextView*>(m_context08)->signature4C == static_cast<int>(0xFF000000))
    {
        result = static_cast<int>(m_field04);
        if (pMesh->id == id)
        {
            CachedSamplerStateSet(wrapper, 0, 0);
            CachedTextureStageStateSet(wrapper, 1, 1, 1);
            CachedTextureStageStateSet(wrapper, 1, 2, 2);
            CachedTextureStageStateSet(wrapper, 1, 3, 1);
            CachedTextureStageStateSet(wrapper, 1, 4, 1);
            CachedTextureStageStateSet(wrapper, 1, 5, 2);
            CachedTextureStageStateSet(wrapper, 1, 6, 1);
            CachedTextureStageStateSet(wrapper, 0, 1, 5);
            CachedTextureStageStateSet(wrapper, 0, 2, 2);
            CachedTextureStageStateSet(wrapper, 0, 3, 0);
            CachedTextureStageStateSet(wrapper, 0, 4, 2);
            CachedTextureStageStateSet(wrapper, 0, 5, 2);
            CachedTextureStageStateSet(wrapper, 0, 6, 0);
            CachedTextureStageStateSet(wrapper, 2, 1, 1);
            return CachedSamplerStateSet(wrapper, 1, 0);
        }
    }
    return result;
}

// 0xC83520: apply-states callback for material selector 0 (stored at m_pApply[0]).
void CRTModEnvMap::ApplyPass0(CRTModEnvMap* self)
{
    void* wrapper = &g_pGfxDevice_1112428;
    CachedTextureStageStateSet(wrapper, 0, 1, 18);
    CachedTextureStageStateSet(wrapper, 0, 3, 2);
    CachedTextureStageStateSet(wrapper, 0, 2, 3);
    CachedTextureStageStateSet(wrapper, 0, 4, 1);
    CachedTextureStageStateSet(wrapper, 1, 1, 7);
    CachedTextureStageStateSet(wrapper, 1, 2, 2);
    CachedTextureStageStateSet(wrapper, 1, 3, 1);
    CachedTextureStageStateSet(wrapper, 1, 4, 2);
    CachedTextureStageStateSet(wrapper, 1, 5, 2);
    const EnvMapMeshView* pMesh = reinterpret_cast<const EnvMapMeshView*>(self->m_field04);
    CachedRenderStateSet(wrapper, 60, pMesh->colorFactor);
}

// 0xC833F0: apply-states callback for material selector 1 (stored at m_pApply[1]).
void CRTModEnvMap::ApplyPass1(CRTModEnvMap* self)
{
    void* wrapper = &g_pGfxDevice_1112428;
    CachedTextureStageStateSet(wrapper, 0, 1, 2);
    CachedTextureStageStateSet(wrapper, 0, 2, 2);
    CachedTextureStageStateSet(wrapper, 0, 4, 1);
    const EnvMapMeshView* pMesh = reinterpret_cast<const EnvMapMeshView*>(self->m_field04);
    CachedTextureStageStateSet(wrapper, 1, 1, pMesh->colorFactor);
    CachedTextureStageStateSet(wrapper, 1, 2, 2);
    CachedTextureStageStateSet(wrapper, 1, 3, 1);
    CachedTextureStageStateSet(wrapper, 1, 4, 2);
    CachedTextureStageStateSet(wrapper, 1, 5, 2);
}

// 0xC833B0 / 0xC833C0: orphan accessors with no call sites. They read dwords at +0x194 and +0x1E0, far
// past the end of the object the constructor builds (it only fills to +0x48). The real owner/size that
// makes those offsets valid is unresolved, so model them through an offset view instead of inflating the
// class; faithful to the single `mov eax,[ecx+offset]; retn` each compiles to.
struct CRTModEnvMapExtendedView
{
    BYTE _r00[0x194];
    int  field194;    // +0x194
    BYTE _r198[0x1E0 - 0x198];
    int  field1E0;    // +0x1E0
};
C_ASSERT(offsetof(CRTModEnvMapExtendedView, field194) == 0x194);
C_ASSERT(offsetof(CRTModEnvMapExtendedView, field1E0) == 0x1E0);

int CRTModEnvMap::GetField194() const
{
    return reinterpret_cast<const CRTModEnvMapExtendedView*>(this)->field194;
}

int CRTModEnvMap::GetField1E0() const
{
    return reinterpret_cast<const CRTModEnvMapExtendedView*>(this)->field1E0;
}
