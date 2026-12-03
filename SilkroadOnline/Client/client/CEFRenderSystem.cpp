#include "CEFRenderSystem.h"

#include <string.h>              // memcpy
#include "BSLib/PoolStl.h"       // LVector<T>::Type (the CPU staging buffers)
#include "CBufRender.h"          // IGfxDevice* g_pGfxDevice_1112428 (the D3D9 device global)

// The one process-wide instance (0x1119EB4).
CEFRenderSystem g_EFRenderSystem;

// ---- shared render helpers / module globals (addresses in comments) ------------------------------
// 0x471360: set a cached render state through the device wrapper (skips the device call when the
// value already matches the cache). Shared with the other render paths.
extern int (__thiscall* CachedRenderStateSet)(void* pWrapper, int nState, int nValue);  // 0x471360

// Texture / FVF bind caches (shared with CScreenDistortion, CTextBoard, ...).
extern IDirect3DBaseTexture9* g_pCurTexStage0;      // 0x1112830
extern int                    g_bTexBindCacheEnabled; // 0x1112E48
extern DWORD                  g_dwCurFVF;           // 0x111282C
extern int                    g_bFvfLocked;         // 0x1112E58

// Stage-0 texture-stage-state caches (one DWORD per D3DTSS_* this class touches).
extern DWORD g_tssColorOp_1112854;    // 0x1112854  D3DTSS_COLOROP
extern DWORD g_tssColorArg1_1112858;  // 0x1112858  D3DTSS_COLORARG1
extern DWORD g_tssColorArg2_111285C;  // 0x111285C  D3DTSS_COLORARG2
extern DWORD g_tssAlphaOp_1112860;    // 0x1112860  D3DTSS_ALPHAOP
extern DWORD g_tssAlphaArg1_1112864;  // 0x1112864  D3DTSS_ALPHAARG1
extern DWORD g_tssAlphaArg2_1112868;  // 0x1112868  D3DTSS_ALPHAARG2

// CPU staging buffers (filled by AppendGeometry, drained by Flush). Pre-sized to the per-batch cap by
// their owner; CEFRenderSystem tracks the live counts in m_nQueuedVertices / m_nQueuedIndices.
extern LVector<SEFVertex>::Type g_efStagingVerts;    // 0x1119F98
extern LVector<WORD>::Type      g_efStagingIndices;  // 0x1119F48

// Dynamic vertex/index buffer providers and the batch flags (owners unresolved - see the sub_ thunks).
extern DWORD g_efDynVbProvider_1119F70;  // 0x1119F70  dynamic vertex-buffer provider object
extern DWORD g_efDynIbProvider_EDBF68;   // 0xEDBF68   dynamic index-buffer provider object
extern IDirect3DIndexBuffer9* g_efIndexBuffer_EDBF6C; // 0xEDBF6C  the dynamic index buffer (SetIndices)
extern int   g_efApplyStatesEnabled_EDBD44; // 0xEDBD44  apply render states before each draw
extern DWORD g_efLargeBatch_1119EAC;        // 0x1119EAC per-batch cap selector (25000 vs 2500)

// Foreign buffer/draw helpers used by Flush / BeginRender. The index names are still sub_ with
// unresolved owners, so they are kept as named typed externs with the call shape recovered from the
// call sites (not reinvented here).
// 0xC02110: acquire the shared dynamic vertex buffer to stream from.
extern IDirect3DVertexBuffer9* (__thiscall* sub_C02110)(void* pProvider);
// 0xC02170: lock the dynamic VB, copy nSize bytes from pSrc, return the base vertex index in
// *pOutBase; nonzero on success.
extern int (__thiscall* sub_C02170)(void* pProvider, const void* pSrc, unsigned nSize, int* pOutBase);
// 0xBEE090: same for the dynamic index buffer; the base index comes back in *pOutBase.
extern int (__thiscall* sub_BEE090)(void* pProvider, const void* pSrc, unsigned nSize, int* pOutBase);
// 0x4E6370: issue the indexed draw through the device wrapper.
extern int (__thiscall* sub_4E6370)(void* pDeviceWrapper, int primType, int baseVertex, int minIndex,
                                    int nVerts, int startIndex, int primCount);

namespace {
    inline IDirect3DDevice9* Device()
    {
        return reinterpret_cast<IDirect3DDevice9*>(g_pGfxDevice_1112428);
    }
    const DWORD EF_FVF = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1;   // 0x142
}

// ---- ctor / dtor ---------------------------------------------------------------------------------
CEFRenderSystem::CEFRenderSystem()
{
    m_ePrimitiveType  = (D3DPRIMITIVETYPE)0;
    m_nQueuedVertices = 0;
    m_nQueuedIndices  = 0;
    m_dwRenderMode    = 0;
    m_pTexture        = NULL;
    m_pRenderStates   = NULL;
}

CEFRenderSystem::~CEFRenderSystem()
{
}

// ---- trivial setters -----------------------------------------------------------------------------
void CEFRenderSystem::SetTexture(IDirect3DBaseTexture9* pTexture)
{
    m_pTexture = pTexture;
}

void CEFRenderSystem::SetRenderStates(const SEFRenderStates* pStates)
{
    m_pRenderStates = pStates;
}

void CEFRenderSystem::SetRenderMode(DWORD dwMode)
{
    m_dwRenderMode = dwMode;   // quirk: stored, never read by this class
}

// ---- BeginRender (0xCAF880) ----------------------------------------------------------------------
void CEFRenderSystem::BeginRender()
{
    m_ePrimitiveType  = (D3DPRIMITIVETYPE)0;
    m_nQueuedVertices = 0;
    m_nQueuedIndices  = 0;

    if (g_dwCurFVF != EF_FVF)
    {
        g_dwCurFVF = EF_FVF;
        if (!g_bFvfLocked)
            Device()->SetFVF(EF_FVF);
    }

    IDirect3DVertexBuffer9* pVB = sub_C02110(&g_efDynVbProvider_1119F70);
    Device()->SetStreamSource(0, pVB, 0, sizeof(SEFVertex));
    Device()->SetIndices(g_efIndexBuffer_EDBF6C);
}

// ---- ApplyRenderStates (0xCAF900) ----------------------------------------------------------------
void CEFRenderSystem::ApplyRenderStates()
{
    if (g_pCurTexStage0 != m_pTexture && g_bTexBindCacheEnabled)
    {
        g_pCurTexStage0 = m_pTexture;
        Device()->SetTexture(0, m_pTexture);
    }

    const SEFRenderStates* rs = m_pRenderStates;
    if (!rs)
        return;

    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_CULLMODE,  rs->dwCullMode);
    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_SRCBLEND,  rs->dwSrcBlend);
    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_DESTBLEND, rs->dwDestBlend);

    if (g_tssColorOp_1112854 != rs->dwColorOp)
    {
        g_tssColorOp_1112854 = rs->dwColorOp;
        Device()->SetTextureStageState(0, D3DTSS_COLOROP, rs->dwColorOp);
    }
    if (g_tssColorArg1_1112858 != rs->dwColorArg1)
    {
        g_tssColorArg1_1112858 = rs->dwColorArg1;
        Device()->SetTextureStageState(0, D3DTSS_COLORARG1, rs->dwColorArg1);
    }
    if (g_tssColorArg2_111285C != rs->dwColorArg2)
    {
        g_tssColorArg2_111285C = rs->dwColorArg2;
        Device()->SetTextureStageState(0, D3DTSS_COLORARG2, rs->dwColorArg2);
    }
    if (g_tssAlphaOp_1112860 != rs->dwAlphaOp)
    {
        g_tssAlphaOp_1112860 = rs->dwAlphaOp;
        Device()->SetTextureStageState(0, D3DTSS_ALPHAOP, rs->dwAlphaOp);
    }
    if (g_tssAlphaArg1_1112864 != rs->dwAlphaArg1)
    {
        g_tssAlphaArg1_1112864 = rs->dwAlphaArg1;
        Device()->SetTextureStageState(0, D3DTSS_ALPHAARG1, rs->dwAlphaArg1);
    }
    if (g_tssAlphaArg2_1112868 != rs->dwAlphaArg2)
    {
        g_tssAlphaArg2_1112868 = rs->dwAlphaArg2;
        Device()->SetTextureStageState(0, D3DTSS_ALPHAARG2, rs->dwAlphaArg2);
    }

    m_pRenderStates = NULL;
}

// ---- Flush (0xCAFA70) ----------------------------------------------------------------------------
void CEFRenderSystem::Flush()
{
    if (m_nQueuedVertices && m_nQueuedIndices)
    {
        // Upload the staged vertices and indices into the dynamic buffers (the checked-iterator
        // preconditions of the original are the MSVC vector[] debug guards, dropped here). Both calls
        // run before the success check, as in the original.
        int baseVertex = 0;
        int baseIndex  = 0;
        int vbOk = sub_C02170(&g_efDynVbProvider_1119F70, &g_efStagingVerts[0],
                              sizeof(SEFVertex) * m_nQueuedVertices, &baseVertex);
        int ibOk = sub_BEE090(&g_efDynIbProvider_EDBF68, &g_efStagingIndices[0],
                              2 * m_nQueuedIndices, &baseIndex);

        if (vbOk && ibOk)
        {
            if (g_efApplyStatesEnabled_EDBD44)
                ApplyRenderStates();

            switch (m_ePrimitiveType)
            {
                case D3DPT_POINTLIST:     // 1: one primitive per index
                    sub_4E6370(&g_pGfxDevice_1112428, D3DPT_POINTLIST, baseVertex, 0,
                               m_nQueuedVertices, baseIndex, m_nQueuedIndices);
                    break;
                case D3DPT_TRIANGLELIST:  // 4: index count / 3
                    sub_4E6370(&g_pGfxDevice_1112428, D3DPT_TRIANGLELIST, baseVertex, 0,
                               m_nQueuedVertices, baseIndex, m_nQueuedIndices / 3);
                    break;
                case D3DPT_TRIANGLESTRIP: // 5: index count - 2
                    sub_4E6370(&g_pGfxDevice_1112428, D3DPT_TRIANGLESTRIP, baseVertex, 0,
                               m_nQueuedVertices, baseIndex, m_nQueuedIndices - 2);
                    break;
                default:
                    break;
            }
        }
    }

    m_nQueuedVertices = 0;
    m_nQueuedIndices  = 0;
}

// ---- AppendGeometry (0xCAFBC0) -------------------------------------------------------------------
int CEFRenderSystem::AppendGeometry(D3DPRIMITIVETYPE primType, const SEFVertex* pVerts, int nVerts,
                                    const WORD* pIndices, int nIndices)
{
    const int cap = g_efLargeBatch_1119EAC ? 25000 : 2500;

    if (m_ePrimitiveType != primType ||
        (int)(nVerts + m_nQueuedVertices) > cap ||
        (int)(nIndices + m_nQueuedIndices) > cap)
    {
        Flush();
        if (m_ePrimitiveType != primType)
            m_ePrimitiveType = primType;
    }

    // Append the vertices directly into the (pre-sized) staging buffer.
    memcpy(&g_efStagingVerts[m_nQueuedVertices], pVerts, sizeof(SEFVertex) * nVerts);

    // Append the indices, rebased by the low word of the current queued-vertex count.
    const WORD wBase = (WORD)m_nQueuedVertices;
    for (int i = 0; i < nIndices; ++i)
        g_efStagingIndices[i + m_nQueuedIndices] = (WORD)(wBase + pIndices[i]);

    m_nQueuedIndices  += nIndices;
    m_nQueuedVertices += nVerts;
    return nVerts;
}

// ---- EndRender (0xCAFCC0) ------------------------------------------------------------------------
void CEFRenderSystem::EndRender()
{
    Flush();
}
