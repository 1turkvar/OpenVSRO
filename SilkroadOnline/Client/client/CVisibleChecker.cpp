#include "CVisibleChecker.h"
#include <string.h>                      // memcpy
#include "EngineCommon/AllocPool.h"      // CAllocPool: the transform-matrix pool (0x1112F10)
#include "CBufRender.h"                  // IGfxDevice* g_pGfxDevice_1112428 (the D3D9 device global)

// ---- shared engine globals / helpers (addresses in comments) -------------------------------------
// The transform-matrix pool (CAllocPoolAlign16, tag 78, 64-byte blocks) and its matching free helper -
// the same pool CCompoundObj/CObjRenderer use for matrices.
extern char g_transformPool;                                         // 0x1112F10
extern void (__thiscall* ReleaseTransformBlock)(void* pMatrix);      // 0xBC0970

// Cached render-state setter / pending-state flush (the render-state cache is &g_pGfxDevice_1112428,
// matching the CRTMod* ports). FlushRenderStates pushes the cached states to the device.
extern int (__thiscall* CachedRenderStateSet)(void* pWrapper, int nState, int nValue);  // 0x471360
extern int (__thiscall* FlushRenderStates)(void* pWrapper);                              // 0x4700A0

// Shared draw-path globals.
extern D3DXMATRIX* g_pShadowWorldMatrix;   // 0x1112E4C  the shadow copy SetTransform reads elsewhere
extern DWORD       g_curFVF;               // 0x111282C  last FVF set on the device
extern int         g_bSkipFvfSet;          // 0x1112E58  when set, skip the actual SetFVF call
extern int         g_drawStat0;            // 0x1112E50  draw-call counters
extern int         g_drawStat1;            // 0x1112E54

namespace {
    inline IDirect3DDevice9* Device()
    {
        // g_pGfxDevice_1112428 is the D3D9 device (its vtable is the device vtable - see CBufRender).
        return reinterpret_cast<IDirect3DDevice9*>(g_pGfxDevice_1112428);
    }
    const DWORD POINT_VERTEX_FVF = D3DFVF_XYZ | D3DFVF_DIFFUSE;   // 0x42 = 66
}

// ---- ctor / dtor ---------------------------------------------------------------------------------
CVisibleChecker::CVisibleChecker()
{
    m_pQuery = 0;
    m_vertex.color = 0xFFFFFFFF;
    m_pWorldMatrix = reinterpret_cast<D3DXMATRIX*>(reinterpret_cast<CAllocPool*>(&g_transformPool)->Alloc());
    D3DXMatrixIdentity(m_pWorldMatrix);   // quirk 5: stays identity for the object's whole lifetime
}

CVisibleChecker::~CVisibleChecker()
{
    Release();
}

// ---- resource management -------------------------------------------------------------------------
void CVisibleChecker::ReleaseQuery()
{
    if (m_pQuery)
    {
        m_pQuery->Release();
        m_pQuery = 0;
    }
}

void CVisibleChecker::Release()
{
    ReleaseQuery();
    if (m_pWorldMatrix)
    {
        ReleaseTransformBlock(m_pWorldMatrix);
        m_pWorldMatrix = 0;
    }
}

bool CVisibleChecker::CreateQuery()
{
    HRESULT hr = Device()->CreateQuery(D3DQUERYTYPE_OCCLUSION, &m_pQuery);
    if (hr == D3DERR_NOTAVAILABLE)
    {
        m_pQuery = 0;
        return false;   // quirk 3: any other failure returns true with m_pQuery undefined
    }
    return true;
}

// ---- shared draw pass ----------------------------------------------------------------------------
void CVisibleChecker::BeginVisibilityPass()
{
    memcpy(g_pShadowWorldMatrix, m_pWorldMatrix, sizeof(D3DXMATRIX));   // 64 bytes
    Device()->SetTransform(D3DTS_WORLD, m_pWorldMatrix);
    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_ZENABLE, TRUE);
    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_ZWRITEENABLE, TRUE);
    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_COLORWRITEENABLE, 0);
    if (g_curFVF != POINT_VERTEX_FVF)
    {
        g_curFVF = POINT_VERTEX_FVF;
        if (!g_bSkipFvfSet)
            Device()->SetFVF(POINT_VERTEX_FVF);
    }
}

void CVisibleChecker::EndVisibilityPass()
{
    // quirk 2: only COLORWRITEENABLE is restored (to all channels); ZENABLE/ZWRITE/FVF are not.
    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_COLORWRITEENABLE, 0xF);
}

bool CVisibleChecker::TestPoint(const D3DXVECTOR3& point)
{
    m_vertex.x = point.x;
    m_vertex.y = point.y;
    m_vertex.z = point.z;
    m_pQuery->Issue(D3DISSUE_BEGIN);
    FlushRenderStates(&g_pGfxDevice_1112428);
    ++g_drawStat0;
    ++g_drawStat1;
    Device()->DrawPrimitiveUP(D3DPT_POINTLIST, 1, &m_vertex, sizeof(SVisibleVertex));
    m_pQuery->Issue(D3DISSUE_END);
    DWORD dwPixels = 0;
    // quirk 6: the spin has no timeout (hangs if the device is lost).
    while (m_pQuery->GetData(&dwPixels, 4, D3DGETDATA_FLUSH) == S_FALSE)
        ;
    return dwPixels > 0;
}

// ---- test entry points ---------------------------------------------------------------------------
bool CVisibleChecker::IsPointVisible(const D3DXVECTOR3* pPos)
{
    if (!m_pQuery)
        return false;
    m_vertex.x = pPos->x;   // the vertex is copied before the pass (matches the original order)
    m_vertex.y = pPos->y;
    m_vertex.z = pPos->z;
    BeginVisibilityPass();
    bool bVisible = TestPoint(*pPos);
    EndVisibilityPass();
    return bVisible;
}

void CVisibleChecker::CheckVectorVisibility(LVector<D3DXVECTOR3>::Type* pVector)
{
    if (!m_pQuery || pVector->empty())
        return;
    BeginVisibilityPass();
    for (LVector<D3DXVECTOR3>::Type::iterator it = pVector->begin(); it != pVector->end(); ++it)
    {
        D3DXVECTOR3 point = *it;
        bool bVisible = TestPoint(point);
        it->x = bVisible ? 1.0f : 0.0f;   // quirk 1: result overwrites the element's x coordinate
    }
    EndVisibilityPass();
}

void CVisibleChecker::CheckListVisibility(LList<D3DXVECTOR3>::Type* pList)
{
    if (!m_pQuery || pList->empty())
        return;
    BeginVisibilityPass();
    for (LList<D3DXVECTOR3>::Type::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        D3DXVECTOR3 point = *it;
        bool bVisible = TestPoint(point);
        it->x = bVisible ? 1.0f : 0.0f;   // quirk 1: result overwrites the node's x coordinate
    }
    EndVisibilityPass();
}
