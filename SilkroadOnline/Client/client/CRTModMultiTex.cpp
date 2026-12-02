#include "CRTModMultiTex.h"
#include "CBufRender.h"   // IGfxDevice + g_pGfxDevice_1112428 (device global at 0x1112428)
#include <string.h>

// ---- cached device setters on the device wrapper (the global at 0x1112428) -------------------------
extern int (__thiscall* CachedRenderStateSet)(void* wrapper, int state, int value);   // 0x471360
extern int (__thiscall* CachedSamplerStateSet)(void* wrapper, int index, int value);  // 0x4702D0

// Running render-pass stage-token counter (shared with the sibling render modifiers).
extern int g_renderPassCounter_11143BC;   // 0x11143BC

// D3D texture-stage-state shadow cache: one 0x80-byte record per stage. Stage 'colorOp' is the state
// written for type 1 (D3DTSS_COLOROP); 'alphaOp' is written for type 4 (D3DTSS_ALPHAOP).
struct TexStageStateShadow { int colorOp; int _r04[2]; int alphaOp; int _r10[28]; };
C_ASSERT(offsetof(TexStageStateShadow, alphaOp) == 0x0C);
C_ASSERT(sizeof(TexStageStateShadow) == 0x80);
extern TexStageStateShadow g_texStageStateShadow_1112854[];   // 0x1112854

// The device's uncached SetTextureStageState: IGfxDevice vtable slot 67 (+0x10C).
static void DeviceSetTextureStageState(int stage, int type, int value)
{
    struct Vtbl67 { void* _s[67]; void (__stdcall* SetTSS)(void* self, int stage, int type, int value); };
    void* dev = g_pGfxDevice_1112428;
    (*reinterpret_cast<Vtbl67**>(dev))->SetTSS(dev, stage, type, value);
}

// Foreign resource manager reached through the render context at 0x1112FB0 (member at +0x1C).
struct MultiTexRenderContext { BYTE _r00[0x1C]; void* pResourceMgr; };   // +0x1C
C_ASSERT(offsetof(MultiTexRenderContext, pResourceMgr) == 0x1C);
extern MultiTexRenderContext g_renderContext_1112FB0;   // 0x1112FB0

// Resource-manager entry points (foreign; addresses in comments; function-pointer globals so the
// __thiscall convention is expressible on the VC2005 toolchain).
extern void* (__thiscall* ReturnThis)(void* flags);                                               // 0xBC49B0
extern int   (__thiscall* LoadResourceAcquireA)(void* mgr, int type, const LString* name, void* flags, int* out); // 0xBCF590
extern void  (__thiscall* ReleaseResourceEntry)(void* mgrSlot, int handle);                       // 0xBEBB20

// The detail-texture mesh/material subobject m_field04 points to.
struct MultiTexMeshView
{
    BYTE    _r00[0x14];
    int     id;           // +0x14  matched against the render-pass id
    BYTE    _r18[0x0C];
    int     selector;     // +0x24  picks m_pApply[0|1] / m_pTeardown[0|1]
    LString name;         // +0x28  detail-texture name
    int     colorFactor;  // +0x44  D3DRS_TEXTUREFACTOR value for the apply pass
};
C_ASSERT(offsetof(MultiTexMeshView, id)          == 0x14);
C_ASSERT(offsetof(MultiTexMeshView, selector)    == 0x24);
C_ASSERT(offsetof(MultiTexMeshView, name)        == 0x28);
C_ASSERT(offsetof(MultiTexMeshView, colorFactor) == 0x44);

// The loaded resource's bound-texture COM subobject (reached at m_resourceHandle+0x50): slot 2 resolves
// its sampler index.
struct ResBindingVtbl { void* _s[2]; int (__thiscall* ResolveSampler)(void* self); };   // slot 2 (+0x08)
struct ResBinding     { ResBindingVtbl* vtbl; };

// 0xC82EC0
CRTModMultiTex::CRTModMultiTex()
{
    // CRTMod::CRTMod ran first; the compiler installs the CRTModMultiTex vftable and constructs m_name2.
    m_stage          = 1;
    m_resourceHandle = 0;
    m_pApply[0]      = &CRTModMultiTex::ApplyPass0;
    m_pApply[1]      = &CRTModMultiTex::ApplyPass1;
    m_pTeardown[0]   = &CRTModMultiTex::TeardownPass0;
    m_pTeardown[1]   = &CRTModMultiTex::TeardownPass1;
    m_field18        = 1;   // mod-type id
}

// 0xC82D50 (real dtor; scalar-deleting thunk 0xC82DE0). Releases the texture; m_name2 and CRTMod::~CRTMod
// are torn down by the compiler-generated epilogue.
CRTModMultiTex::~CRTModMultiTex()
{
    ReleaseResource();
}

// 0xC82E00 (vslot 1)
int CRTModMultiTex::Initialize(int param0C, int context08, int param10, int param04, int param14)
{
    int result = CRTMod::Initialize(param0C, context08, param10, param04, param14);
    if (!result)
        return result;
    m_resourceHandle = 0;
    const char* src = reinterpret_cast<const MultiTexMeshView*>(param04)->name.c_str();
    m_name2.assign(src, strlen(src));
    return 1;
}

// 0xC82A90
void CRTModMultiTex::ReleaseResource()
{
    if (m_resourceHandle)
    {
        void* mgr = g_renderContext_1112FB0.pResourceMgr;
        ReleaseResourceEntry(&mgr, m_resourceHandle);
        m_resourceHandle = 0;
    }
}

// 0xC82CB0
int CRTModMultiTex::AcquireResource()
{
    BYTE flags;
    ReturnThis(&flags);
    void* mgr = g_renderContext_1112FB0.pResourceMgr;
    return LoadResourceAcquireA(mgr, 4, &m_name2, &flags, &m_resourceHandle);
}

// 0xC82CE0 (vslot 4)
int CRTModMultiTex::Reserved04(int id, int /*param2*/, int* pStateFlags)
{
    int result = reinterpret_cast<int>(pStateFlags);
    if ((*pStateFlags & 0x20000) == 0 && MeetsContextThreshold())
    {
        const MultiTexMeshView* mesh = reinterpret_cast<const MultiTexMeshView*>(m_field04);
        if (mesh->id == id)
        {
            m_stage = ++g_renderPassCounter_11143BC;
            if (m_resourceHandle == 0)
                AcquireResource();
            ResBinding* binding = reinterpret_cast<ResBinding*>(reinterpret_cast<char*>(m_resourceHandle) + 0x50);
            int sampler = binding->vtbl->ResolveSampler(binding);
            CachedSamplerStateSet(&g_pGfxDevice_1112428, m_stage, sampler);
            return m_pApply[mesh->selector](this);
        }
    }
    return result;
}

// 0xC82BA0 (vslot 5)
int CRTModMultiTex::Reserved05(int id, int* pStateFlags)
{
    int result = reinterpret_cast<int>(pStateFlags);
    if ((*pStateFlags & 0x20000) == 0 && MeetsContextThreshold())
    {
        const MultiTexMeshView* mesh = reinterpret_cast<const MultiTexMeshView*>(m_field04);
        if (mesh->id == id)
        {
            CachedSamplerStateSet(&g_pGfxDevice_1112428, m_stage, 0);
            m_pTeardown[mesh->selector](this);
            result = --g_renderPassCounter_11143BC;
            m_stage = result;
        }
    }
    return result;
}

// 0xC82E70
int CRTModMultiTex::ApplyPass0(CRTModMultiTex* self)
{
    if (g_texStageStateShadow_1112854[self->m_stage].colorOp != 14)
    {
        g_texStageStateShadow_1112854[self->m_stage].colorOp = 14;
        DeviceSetTextureStageState(self->m_stage, 1, 14);
    }
    const MultiTexMeshView* mesh = reinterpret_cast<const MultiTexMeshView*>(self->m_field04);
    CachedRenderStateSet(&g_pGfxDevice_1112428, 60, mesh->colorFactor);
    return 16;
}

// 0xC82C00
int CRTModMultiTex::TeardownPass0(CRTModMultiTex* self)
{
    if (g_texStageStateShadow_1112854[self->m_stage].colorOp != 1)
    {
        g_texStageStateShadow_1112854[self->m_stage].colorOp = 1;
        DeviceSetTextureStageState(self->m_stage, 1, 1);
    }
    return 16;
}

// 0xC82C40
int CRTModMultiTex::TeardownPass1(CRTModMultiTex* self)
{
    if (g_texStageStateShadow_1112854[self->m_stage].colorOp != 1)
    {
        g_texStageStateShadow_1112854[self->m_stage].colorOp = 1;
        DeviceSetTextureStageState(self->m_stage, 1, 1);
    }
    if (g_texStageStateShadow_1112854[self->m_stage].alphaOp != 1)
    {
        g_texStageStateShadow_1112854[self->m_stage].alphaOp = 1;
        DeviceSetTextureStageState(self->m_stage, 4, 1);
    }
    return 32;
}
