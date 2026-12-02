#include "CRTModBumpEnv.h"
#include "CBufRender.h"   // IGfxDevice + the render-device global g_pGfxDevice_1112428 (0x1112428)

extern "C" void __cdecl _invalid_parameter_noinfo(void);   // CRT: _SECURE_SCL range-check trap

// ---- cached render-state setters on the device wrapper (the global at 0x1112428) -------------------
extern int (__thiscall* CachedRenderStateSet)(void* wrapper, int state, int value);                    // 0x471360
extern int (__thiscall* CachedTextureStageStateSet)(void* wrapper, int stage, int type, int value);    // 0x470010
extern int (__thiscall* CachedSamplerStateSet)(void* wrapper, int index, int value);                   // 0x4702D0

// Module globals (addresses in comments; named, not raw g_dword_).
extern int g_rtModBumpEnabled_1113148;     // 0x1113148  master enable for the bump render pass
extern int g_renderPassCounter_11143BC;    // 0x11143BC  running stage-token allocation counter

// Foreign render context object (0x1112FB0). 0xBC1030 returns its +0x20 texture resolver; 0xBC10F0
// returns its +0x164 current render mode.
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
    BYTE                    _r24[0x164 - 0x24];
    int                     renderMode;   // +0x164 (returned by 0xBC10F0)
};
C_ASSERT(offsetof(RenderContextView, pResolver) == 0x20);
C_ASSERT(offsetof(RenderContextView, renderMode) == 0x164);
extern RenderContextView g_renderContext_1112FB0;   // 0x1112FB0

// A pooled pointer-vector image ({proxy, first, last}); used by VectorAt's range check.
struct CheckedVec
{
    void* proxy;    // +0x00
    char* first;    // +0x04
    char* last;     // +0x08
};

// The animated mesh/material subobject m_field04 points to. Only the fields the passes touch are modeled.
struct BumpMeshView
{
    BYTE       _r00[0x14];
    int        id;              // +0x14  matched against the render-pass id
    BYTE       _r18[0x0C];
    int        textureHandle;   // +0x24  resolved to a stage index
    int        field28;         // +0x28  stage-11 argument for the second token
    int        applySelector;   // +0x2C  picks m_pApply[0|1]
    int        colorFactor;     // +0x30  factor written by the apply callbacks
    int        bump34;          // +0x34  bump stage args (types 7..10)
    int        bump38;          // +0x38
    int        bump3C;          // +0x3C
    int        bump40;          // +0x40
    BYTE       _r44[0x08];
    CheckedVec vec4C;           // +0x4C  per-id binding vector, indexed by the render id
};
C_ASSERT(offsetof(BumpMeshView, id) == 0x14);
C_ASSERT(offsetof(BumpMeshView, textureHandle) == 0x24);
C_ASSERT(offsetof(BumpMeshView, bump34) == 0x34);
C_ASSERT(offsetof(BumpMeshView, vec4C) == 0x4C);

// The bump-binding COM-like subobject reached through vec[id] -> +0x1C: its vtable pointer sits at +0x50
// and slot 2 resolves the bump texture stage.
struct BumpBindingVtbl
{
    void* _slot0;
    void* _slot1;
    int (__thiscall* ResolveBumpStage)(void* self, int param);   // slot 2 (+0x08)
};
struct BumpBindingObj
{
    BYTE             _r00[0x50];
    BumpBindingVtbl* vtbl;    // +0x50
};

// 0xC83E20
CRTModBumpEnv::CRTModBumpEnv()
{
    // CRTMod::CRTMod ran first; the compiler installs the CRTModBumpEnv vftable.
    m_stage0 = 1;
    m_stage1 = 2;
    m_pApply[0] = &CRTModBumpEnv::ApplyBumpPass0;
    m_pApply[1] = &CRTModBumpEnv::ApplyBumpPass1;
    m_field18   = 4;    // mod-type id
}

// 0xC83AC0 (real dtor; scalar-deleting thunk 0xC83AE0 is compiler-generated).
CRTModBumpEnv::~CRTModBumpEnv() {}

// 0xC83C30 (vslot 4)
int CRTModBumpEnv::Reserved04(int id, int param2, int* /*pStateFlags*/)
{
    int result = MeetsContextThreshold();
    if (!result || !g_rtModBumpEnabled_1113148)
        return result;

    const BumpMeshView* pMesh = reinterpret_cast<const BumpMeshView*>(m_field04);
    if (pMesh->id != id)
        return result;

    m_stage0 = ++g_renderPassCounter_11143BC;
    m_stage1 = ++g_renderPassCounter_11143BC;

    void** ppElem = reinterpret_cast<void**>(VectorAt(const_cast<CheckedVec*>(&pMesh->vec4C), id));
    if (!*ppElem)
        return result;

    BumpBindingObj* pBinding = *reinterpret_cast<BumpBindingObj**>(static_cast<char*>(*ppElem) + 0x1C);
    if (!pBinding)
        return result;

    void* wrapper = &g_pGfxDevice_1112428;
    int bumpStage = pBinding->vtbl->ResolveBumpStage(&pBinding->vtbl, param2);
    CachedSamplerStateSet(wrapper, m_stage0, bumpStage);
    CachedTextureStageStateSet(wrapper, m_stage0, 11, 0);
    if (g_renderContext_1112FB0.renderMode == 60)   // 0xBC10F0
        CachedTextureStageStateSet(wrapper, m_stage0, 1, 22);
    else
        CachedTextureStageStateSet(wrapper, m_stage0, 1, 23);
    CachedTextureStageStateSet(wrapper, m_stage0, 2, 2);
    CachedTextureStageStateSet(wrapper, m_stage0, 3, 1);
    CachedTextureStageStateSet(wrapper, m_stage0, 7, pMesh->bump34);
    CachedTextureStageStateSet(wrapper, m_stage0, 8, pMesh->bump38);
    CachedTextureStageStateSet(wrapper, m_stage0, 9, pMesh->bump3C);
    CachedTextureStageStateSet(wrapper, m_stage0, 10, pMesh->bump40);

    RenderTextureResolver* pResolver = g_renderContext_1112FB0.pResolver;   // 0xBC1030
    int texStage = pResolver->vtbl->ResolveStage(pResolver, pMesh->textureHandle);
    CachedSamplerStateSet(wrapper, m_stage1, texStage);
    CachedTextureStageStateSet(wrapper, m_stage1, 11, pMesh->field28);

    return m_pApply[pMesh->applySelector](this);
}

// 0xC83BA0 (vslot 5)
int CRTModBumpEnv::Reserved05(int id, int* /*pStateFlags*/)
{
    int result = MeetsContextThreshold();
    if (result && g_rtModBumpEnabled_1113148)
    {
        const BumpMeshView* pMesh = reinterpret_cast<const BumpMeshView*>(m_field04);
        if (pMesh->id == id)
        {
            void* wrapper = &g_pGfxDevice_1112428;
            CachedSamplerStateSet(wrapper, m_stage0, 0);
            CachedSamplerStateSet(wrapper, m_stage1, 0);
            CachedTextureStageStateSet(wrapper, m_stage1, 11, 1);
            CachedTextureStageStateSet(wrapper, m_stage0, 1, 1);
            CachedTextureStageStateSet(wrapper, m_stage1, 1, 1);
            g_renderPassCounter_11143BC -= 2;
            m_stage0 -= 2;
            m_stage1 -= 2;
            return -2;
        }
    }
    return result;
}

// 0xC83DD0: apply-states callback for material selector 0 (stored at m_pApply[0]).
int CRTModBumpEnv::ApplyBumpPass0(CRTModBumpEnv* self)
{
    void* wrapper = &g_pGfxDevice_1112428;
    CachedTextureStageStateSet(wrapper, self->m_stage1, 1, 14);
    const BumpMeshView* pMesh = reinterpret_cast<const BumpMeshView*>(self->m_field04);
    return CachedRenderStateSet(wrapper, 60, pMesh->colorFactor);
}

// 0xC5AEE0
int CRTModBumpEnv::VectorAt(void* pVec, unsigned int index)
{
    const CheckedVec* v = reinterpret_cast<const CheckedVec*>(pVec);
    if (!v->first || index >= static_cast<unsigned int>((v->last - v->first) >> 2))
        _invalid_parameter_noinfo();
    return reinterpret_cast<int>(v->first) + 4 * static_cast<int>(index);
}

// 0xC83AD0: orphan accessor, no call sites; reads a dword at +0x198 past the constructed object. Modeled
// through an offset view (see the matching note in CRTModEnvMap.cpp).
struct CRTModBumpEnvExtendedView
{
    BYTE _r00[0x198];
    int  field198;    // +0x198
};
C_ASSERT(offsetof(CRTModBumpEnvExtendedView, field198) == 0x198);

int CRTModBumpEnv::GetField198() const
{
    return reinterpret_cast<const CRTModBumpEnvExtendedView*>(this)->field198;
}
