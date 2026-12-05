#include "CEFElement.h"

#include <string.h>          // memcpy

#include "CEFEffect.h"
#include "CRStateMgr.h"
#include "CEFStoredObject.h"
#include "CEFUpdater.h"
#include "IEECommand.h"
#include "SEFShapeMesh.h"

LVector<SEFVertex>::Type g_EFScratchVertices;    // 0x01114F9C
LVector<WORD>::Type      g_EFScratchIndices;     // 0x01114FAC

// 0xEDB070: the unit square of RenderQuad (white, the full texture) and its two triangles (0xEDB060).
static const SEFVertex s_quadVertices[4] =
{
    { -0.5f,  0.5f, 0.0f, 0xFFFFFFFF, 0.0f, 0.0f },
    {  0.5f,  0.5f, 0.0f, 0xFFFFFFFF, 1.0f, 0.0f },
    {  0.5f, -0.5f, 0.0f, 0xFFFFFFFF, 1.0f, 1.0f },
    { -0.5f, -0.5f, 0.0f, 0xFFFFFFFF, 0.0f, 1.0f }
};
static const WORD s_quadIndices[6] = { 0, 1, 2, 0, 2, 3 };

// A vertex scaled by the element's scale and placed by its drawing transform.
static void PlaceVertex(SEFVertex& vertex, const CEFElement* pElement)
{
    vertex.x *= pElement->m_vScale.x;
    vertex.y *= pElement->m_vScale.y;
    vertex.z *= pElement->m_vScale.z;
    TransformPoint3Affine(reinterpret_cast<D3DXVECTOR3*>(&vertex.x), &pElement->m_matWorld);
}

// 0xC86AA0
CEFElement::CEFElement()
    : m_groups(&CEFGroup::m_pPrevSourceGroup, &CEFGroup::m_pNextSourceGroup)
{
    D3DXMatrixIdentity(&m_matResolved);
    D3DXMatrixIdentity(&m_matLocal);
    D3DXMatrixIdentity(&m_matRotationVelocity);
    D3DXMatrixIdentity(&m_matShapeRotation);
    D3DXMatrixIdentity(&m_matShapeRotVelocity);
    D3DXMatrixIdentity(&m_matWorld);
}

// 0xC86B90
CEFElement::~CEFElement()
{
}

// 0xC87A20
char CEFElement::RequestRetirement()
{
    m_pGroup->m_fEmitted -= 1.0f;
    m_pGroup->m_pUpdater->m_pEffect->m_elements.Remove(this);
    m_pGroup->m_pUpdater->m_elements.Remove(this);
    m_pGroup->m_elements.Remove(this);

    // Every group this element emits retires (and unlinks itself from m_groups).
    while (m_groups.GetHead())
        m_groups.GetHead()->RequestRetirement();

    m_retirementRequested = 1;
    if (m_referenceCount == 0)
    {
        m_retirementDispatched = 1;
        OnRetirementReady();    // back into the pool: the element is not touched afterwards
    }
    return 1;
}

// 0xC87AA0
// BUG(CL-2050): the group's count drops without a zero check.
void CEFElement::OnRetirementReady()
{
    m_pGroup->m_pUpdater->m_transformElements.Remove(this);

    CEFGroup* pGroup = m_pGroup;
    if (--pGroup->m_referenceCount == 0 && pGroup->m_retirementRequested == 1)
    {
        pGroup->m_retirementDispatched = 1;
        pGroup->OnRetirementReady();
    }
    Recycle();
}

// 0xC87AE0
void CEFElement::QueueRetirement()
{
    m_bRetireQueued = 1;
    m_pGroup->m_pUpdater->m_retiredElements.Append(this);
}

// 0xC883D0
void CEFElement::CacheRenderResource()
{
    CEFStoredObject* pStored = m_pGroup->m_pUpdater->m_pStoredObject;
    if (pStored->m_renderCommand.m_pCommand->m_nCommandId == 0)     // "RenderNone"
    {
        m_pRenderResource = NULL;
        m_hTexture = 0;
        return;
    }

    LVector<SEFRenderData::SResource*>::Type& resources = pStored->m_renderData.resources;
    m_pRenderResource = resources.empty() ? NULL : resources.front();
    if (m_pRenderResource && !m_pRenderResource->hObjects.empty())
        m_hTexture = m_pRenderResource->hObjects.front();
    else
        m_hTexture = 0;
}

// 0xC88490
void CEFElement::Init()
{
    CacheRenderResource();

    // The orientation of the source element; a group that detaches the rotation keeps only the
    // translation rows.
    CEFElement* pSource = m_pGroup->m_pSourceElement;
    m_matLocal = pSource->m_matLocal;
    m_matResolved = pSource->m_matResolved;
    if (m_pGroup->m_bDetachRotation & 1)
    {
        D3DXVECTOR3 vTranslation(m_matLocal._41, m_matLocal._42, m_matLocal._43);
        D3DXMatrixIdentity(&m_matLocal);
        m_matLocal._41 = vTranslation.x;
        m_matLocal._42 = vTranslation.y;
        m_matLocal._43 = vTranslation.z;

        vTranslation = D3DXVECTOR3(m_matResolved._41, m_matResolved._42, m_matResolved._43);
        D3DXMatrixIdentity(&m_matResolved);
        m_matResolved._41 = vTranslation.x;
        m_matResolved._42 = vTranslation.y;
        m_matResolved._43 = vTranslation.z;
    }
    D3DXMatrixInverse(&m_matResolved, NULL, &m_matResolved);
    m_matLocal *= m_matResolved;
    D3DXMatrixIdentity(&m_matRotationVelocity);

    // The position of the source, made relative to the group's position anchor.
    pSource = m_pGroup->m_pSourceElement;
    m_vSavedPosition = pSource->m_vPosition;
    m_vPosition = m_vSavedPosition;
    m_vDisplacement = pSource->m_vDisplacement;
    if (CEFElement* pAnchor = m_pGroup->m_pPositionAnchor)
    {
        m_vDisplacement -= pAnchor->m_vDisplacement;
        m_vPosition += pAnchor->m_vSavedPosition - pAnchor->m_vPosition;
    }

    D3DXMatrixIdentity(&m_matShapeRotation);
    D3DXMatrixIdentity(&m_matShapeRotVelocity);
    m_vScale = D3DXVECTOR3(1.0f, 1.0f, 1.0f);
    m_bMatrixChanged = 0;
    m_dwDiffuse = 0xFFFFFFFF;
    m_fTexU = 0.0f;
    m_fTexV = 0.0f;
    m_fTexWidth = 1.0f;
    m_fTexHeight = 1.0f;

    CEFUpdater* pUpdater = m_pGroup->m_pUpdater;
    pUpdater->m_transformElements.Append(this);
    m_bRetireQueued = 0;
    ++m_pGroup->m_referenceCount;
    m_pGroup->m_elements.Append(this);
    pUpdater->m_elements.Append(this);
    pUpdater->m_pEffect->m_elements.Append(this);
    m_nFrame = 0;
}

// 0xC8C210
void CEFElement::RenderQuad()
{
    if (g_EFScratchVertices.size() < 4)
        g_EFScratchVertices.resize(4);
    SEFVertex* pVertices = &g_EFScratchVertices[0];
    memcpy(pVertices, s_quadVertices, sizeof(s_quadVertices));
    for (int i = 0; i < 4; ++i)
    {
        PlaceVertex(pVertices[i], this);
        pVertices[i].color = m_dwDiffuse;
    }

    // The texture rectangle, clockwise from the top left.
    pVertices[0].u = m_fTexU;
    pVertices[0].v = m_fTexV;
    pVertices[1].u = m_fTexU + m_fTexWidth;
    pVertices[1].v = m_fTexV;
    pVertices[2].u = m_fTexU + m_fTexWidth;
    pVertices[2].v = m_fTexV + m_fTexHeight;
    pVertices[3].u = m_fTexU;
    pVertices[3].v = m_fTexV + m_fTexHeight;

    g_EFRenderSystem.AppendGeometry(D3DPT_TRIANGLELIST, &g_EFScratchVertices[0], 4, s_quadIndices, 6);
}

// 0xC8BF50
void CEFElement::RenderMesh()
{
    if (!m_pRenderResource || !m_pRenderResource->hShape)
        return;
    const SEFShapeMesh* pMesh = reinterpret_cast<const SEFShapeMesh*>(m_pRenderResource->hShape);

    if (g_EFScratchVertices.size() < pMesh->nVertices)
        g_EFScratchVertices.resize(pMesh->nVertices);
    SEFVertex* pVertices = &g_EFScratchVertices[0];
    memcpy(pVertices, pMesh->pVertices, pMesh->nVertices * sizeof(SEFVertex));
    for (int i = 0; i < pMesh->nVertices; ++i)
    {
        PlaceVertex(pVertices[i], this);
        pVertices[i].color = m_dwDiffuse;
        pVertices[i].u = pVertices[i].u * m_fTexWidth + m_fTexU;
        pVertices[i].v = m_fTexHeight * pVertices[i].v + m_fTexV;
    }

    if (g_EFScratchIndices.size() < pMesh->nIndices)
        g_EFScratchIndices.resize(pMesh->nIndices, 0);
    for (int i = 0; i < pMesh->nIndices; ++i)
        g_EFScratchIndices[i] = pMesh->pIndices[i];

    // Drawn element by element (no batching), a depth-writing mesh is flushed on its own.
    BOOL bOwnDepthPass = !m_bNoZWrite && !g_bEFBatchRender;
    if (bOwnDepthPass)
    {
        g_EFRenderSystem.Flush();
        g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    }
    g_EFRenderSystem.AppendGeometry(D3DPT_TRIANGLELIST, &g_EFScratchVertices[0], pMesh->nVertices,
                                    &g_EFScratchIndices[0], pMesh->nIndices);
    if (bOwnDepthPass)
    {
        g_EFRenderSystem.Flush();
        g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    }
}
