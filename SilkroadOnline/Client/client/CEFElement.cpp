#include "CEFElement.h"

#include <string.h>          // memcpy

#include "CEEBlend.h"
#include "CEFEffect.h"
#include "CRStateMgr.h"
#include "CEFStoredObject.h"
#include "CEFUpdater.h"
#include "IEECommand.h"
#include "CEFMesh.h"
#include "CEFSystem.h"          // EFRandomFloat01 / EFRandomFloatSigned
#include "defblend.h"
#include "EngineCommon/EngineMath.h"   // Vector4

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
        m_pTexture = NULL;
        return;
    }

    LVector<SEFRenderData::SResource*>::Type& resources = pStored->m_renderData.resources;
    m_pRenderResource = resources.empty() ? NULL : resources.front();
    if (m_pRenderResource && !m_pRenderResource->textures.empty())
        m_pTexture = m_pRenderResource->textures.front();
    else
        m_pTexture = NULL;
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
    if (!m_pRenderResource || !m_pRenderResource->pMesh)
        return;
    const CEFMesh* pMesh = m_pRenderResource->pMesh;

    if (g_EFScratchVertices.size() < pMesh->m_nVertices)
        g_EFScratchVertices.resize(pMesh->m_nVertices);
    SEFVertex* pVertices = &g_EFScratchVertices[0];
    memcpy(pVertices, pMesh->m_pVertices, pMesh->m_nVertices * sizeof(SEFVertex));
    for (int i = 0; i < pMesh->m_nVertices; ++i)
    {
        PlaceVertex(pVertices[i], this);
        pVertices[i].color = m_dwDiffuse;
        pVertices[i].u = pVertices[i].u * m_fTexWidth + m_fTexU;
        pVertices[i].v = m_fTexHeight * pVertices[i].v + m_fTexV;
    }

    if (g_EFScratchIndices.size() < pMesh->m_nIndices)
        g_EFScratchIndices.resize(pMesh->m_nIndices, 0);
    for (int i = 0; i < pMesh->m_nIndices; ++i)
        g_EFScratchIndices[i] = pMesh->m_pIndices[i];

    // Drawn element by element (no batching), a depth-writing mesh is flushed on its own.
    BOOL bOwnDepthPass = !m_bNoZWrite && !g_bEFBatchRender;
    if (bOwnDepthPass)
    {
        g_EFRenderSystem.Flush();
        g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    }
    g_EFRenderSystem.AppendGeometry(D3DPT_TRIANGLELIST, &g_EFScratchVertices[0], pMesh->m_nVertices,
                                    &g_EFScratchIndices[0], pMesh->m_nIndices);
    if (bOwnDepthPass)
    {
        g_EFRenderSystem.Flush();
        g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    }
}

// ---- the key commands of the user program ----------------------------------------------------------

typedef CEEBlend<D3DXVECTOR3, defblend<D3DXVECTOR3> > EFVectorBlend;
C_ASSERT(sizeof(EFVectorBlend) == 0x18);

// v transformed by the 4x4 row matrix (translation included; 0x410C30).
static D3DXVECTOR3 TransformedBy(const D3DXVECTOR3& v, const D3DXMATRIX& m)
{
    D3DXVECTOR3 vOut = v;
    TransformPoint3Affine(&vOut, &m);
    return vOut;
}

// A random vector of a cone around the y axis (the "AngleVector1" parameters): a length between
// cone.x and cone.y along y, tilted about z by up to cone.z, then turned about y by a random angle.
static D3DXVECTOR3 RandomConeVector(const D3DXVECTOR3& cone)
{
    D3DXVECTOR3 v(0.0f, EFRandomFloat01() * (cone.y - cone.x) + cone.x, 0.0f);
    D3DXMATRIX matRotation;
    D3DXMatrixRotationZ(&matRotation, EFRandomFloat01() * cone.z);
    TransformPoint3Affine(&v, &matRotation);
    D3DXMatrixRotationY(&matRotation, EFRandomFloat01() * 6.2831855f);
    TransformPoint3Affine(&v, &matRotation);
    return v;
}

// A random point of the unit sphere (rejection sampling of the cube [-1, 1]^3).
static void RandomPointInUnitSphere(D3DXVECTOR3* pPoint)
{
    do
    {
        pPoint->x = EFRandomFloatSigned();
        pPoint->y = EFRandomFloatSigned();
        pPoint->z = EFRandomFloatSigned();
    }
    while (pPoint->y * pPoint->y + pPoint->x * pPoint->x + pPoint->z * pPoint->z > 1.0f);
}

// The vector parameter of a command.
static const D3DXVECTOR3& VectorParam(IEECommand* pCommand)
{
    return *static_cast<const D3DXVECTOR3*>(pCommand->GetParameter0());
}

// The matrix parameter of a command.
static const D3DXMATRIX& MatrixParam(IEECommand* pCommand)
{
    return *static_cast<const D3DXMATRIX*>(pCommand->GetParameter0());
}

// The entry of a per-frame table parameter at the command's index.
template <class T>
static const T& FrameParam(IEECommand* pCommand)
{
    return (*static_cast<const typename LVector<T>::Type*>(pCommand->GetParameter0()))[pCommand->m_nIndex];
}

// 0xC893F0
// The command ids come in families that differ only in the frame the value is taken in: "local" (the
// element's own orientation m_matLocal), "source" (the element that emitted the group,
// m_pGroup->m_pSourceElement) and "previous" (the element emitted before this one, m_pPrevInGroup;
// those commands do nothing for the first element of a group). A key value is either the parameter's
// own value or, for the per-frame tables, the entry at the command's index (IEECommand::m_nIndex).
// The ids are the registered command plus its source's option byte (the factories of the EasyFx
// start-up 0xCA0500): SetRotationMat 0x00, SetRVelocityMat 0x04, SetRotation 0x05, SetRVelocity 0x09,
// SetRotationAxis 0x0A, SetRVelocityAxis 0x0E, SetBANRot 0x0F, SetPosition 0x13, SetConePos 0x1F,
// SetBANPos 0x2B, SetSpherePos 0x37, SetVelocity 0x3A, SetConeVel 0x3E, Force 0x42, ConeForce 0x46,
// Attraction 0x4A, TextureSlide 0x4C, SetGraphScale 0x4D, SetGraphRandomScale 0x4E, SetGraphDiffuse
// 0x4F, SetShapeRot 0x50, SetShapeRotVel 0x51.
void CEFElement::ApplyKeyCommands(LList<IEECommand*>::Type& commands)
{
    // The scratch offset of the cone and attraction commands. BUG(CL-2056): command 0x37 scales what
    // an earlier command of the call left here (uninitialised in the original when none ran) instead
    // of its random point.
    D3DXVECTOR3 vScratch(0.0f, 0.0f, 0.0f);

    for (LList<IEECommand*>::Type::iterator it = commands.begin(); it != commands.end(); ++it)
    {
        IEECommand* pCommand = *it;
        CEFElement* pSource = m_pGroup->m_pSourceElement;
        CEFElement* pPrev = m_pPrevInGroup;

        switch (pCommand->m_nCommandId)
        {
        // ---- orientation: the matrix parameter ------------------------------------------------------
        case 0x00: case 0x05: case 0x0A:
            m_bMatrixChanged = 1;
            m_matLocal = MatrixParam(pCommand);
            break;
        case 0x01: case 0x06: case 0x0B:
            m_bMatrixChanged = 1;
            m_matLocal = MatrixParam(pCommand) * m_matLocal;
            break;
        case 0x02: case 0x07: case 0x0C:
            m_bMatrixChanged = 1;
            m_matLocal = MatrixParam(pCommand);
            m_matLocal *= pSource->m_matLocal;
            break;
        case 0x03: case 0x08: case 0x0D:
            if (pPrev)
            {
                m_bMatrixChanged = 1;
                m_matLocal = MatrixParam(pCommand);
                m_matLocal *= pPrev->m_matLocal;
            }
            break;
        case 0x04: case 0x09: case 0x0E:
            m_matRotationVelocity = MatrixParam(pCommand);
            break;

        // ---- orientation: the matrix of the frame ---------------------------------------------------
        case 0x0F:
            m_bMatrixChanged = 1;
            m_matLocal = FrameParam<D3DXMATRIX>(pCommand);
            break;
        case 0x10:
            m_bMatrixChanged = 1;
            m_matLocal *= FrameParam<D3DXMATRIX>(pCommand);
            break;
        case 0x11:
            m_bMatrixChanged = 1;
            m_matLocal = FrameParam<D3DXMATRIX>(pCommand);
            m_matLocal *= pSource->m_matLocal;
            break;
        case 0x12:
            if (pPrev)
            {
                m_bMatrixChanged = 1;
                m_matLocal = FrameParam<D3DXMATRIX>(pCommand);
                m_matLocal *= pPrev->m_matLocal;
            }
            break;

        // ---- position: the vector parameter (0x13..0x1E) and the vector of the frame (0x2B..0x36) ---
        // Both families: (id - first) % 3 picks the anchor (none, the source's position, the previous
        // one's), (id - first) / 3 the frame of the offset (world, local, the source's, the previous
        // one's); an anchor or frame of the previous element needs one.
        case 0x13: case 0x14: case 0x15: case 0x16: case 0x17: case 0x18:
        case 0x19: case 0x1A: case 0x1B: case 0x1C: case 0x1D: case 0x1E:
        case 0x2B: case 0x2C: case 0x2D: case 0x2E: case 0x2F: case 0x30:
        case 0x31: case 0x32: case 0x33: case 0x34: case 0x35: case 0x36:
        {
            bool bFrameTable = pCommand->m_nCommandId >= 0x2B;
            int nCommand = pCommand->m_nCommandId - (bFrameTable ? 0x2B : 0x13);
            int nAnchor = nCommand % 3;
            int nFrame = nCommand / 3;
            if ((nAnchor == 2 || nFrame == 3) && !pPrev)
                break;
            const D3DXVECTOR3& vOffset = bFrameTable ? FrameParam<D3DXVECTOR3>(pCommand) : VectorParam(pCommand);
            if (nAnchor == 1)
                m_vPosition = pSource->m_vPosition;
            else if (nAnchor == 2)
                m_vPosition = pPrev->m_vPosition;
            switch (nFrame)
            {
            case 0: m_vPosition += vOffset;                                     break;
            case 1: m_vPosition += TransformedBy(vOffset, m_matLocal);          break;
            case 2: m_vPosition += TransformedBy(vOffset, pSource->m_matLocal); break;
            case 3: m_vPosition += TransformedBy(vOffset, pPrev->m_matLocal);   break;
            }
            break;
        }

        // ---- position: a random vector of a cone (0x1F..0x2A) --------------------------------------
        // (id - 0x1F) / 3 picks the frame of the cone (world, local, the source's, the previous one's),
        // (id - 0x1F) % 3 the anchor; with an anchor the vector is built in m_vPosition itself.
        case 0x1F: case 0x20: case 0x21: case 0x22: case 0x23: case 0x24:
        case 0x25: case 0x26: case 0x27: case 0x28: case 0x29: case 0x2A:
        {
            int nCommand = pCommand->m_nCommandId - 0x1F;
            int nAnchor = nCommand % 3;
            int nFrame = nCommand / 3;
            if ((nAnchor == 2 || nFrame == 3) && !pPrev)
                break;
            const D3DXMATRIX* pFrame = NULL;
            if (nFrame == 1)
                pFrame = &m_matLocal;
            else if (nFrame == 2)
                pFrame = &pSource->m_matLocal;
            else if (nFrame == 3)
                pFrame = &pPrev->m_matLocal;

            if (nAnchor == 0)
            {
                vScratch = RandomConeVector(VectorParam(pCommand));
                if (pFrame)
                    TransformPoint3Affine(&vScratch, pFrame);
                m_vPosition += vScratch;
            }
            else
            {
                m_vPosition = RandomConeVector(VectorParam(pCommand));
                if (pFrame)
                    TransformPoint3Affine(&m_vPosition, pFrame);
                m_vPosition += (nAnchor == 1 ? pSource : pPrev)->m_vPosition;
            }
            break;
        }

        // ---- position: a random point of a sphere scaled by the vector parameter --------------------
        case 0x37:
            RandomPointInUnitSphere(&m_vPosition);
            vScratch.x *= VectorParam(pCommand).x;
            vScratch.y *= VectorParam(pCommand).y;
            vScratch.z *= VectorParam(pCommand).z;
            m_vPosition += vScratch;
            break;
        case 0x38:
        case 0x39:
        {
            CEFElement* pAnchor = pCommand->m_nCommandId == 0x38 ? pSource : pPrev;
            if (!pAnchor)
                break;
            RandomPointInUnitSphere(&m_vPosition);
            const D3DXVECTOR3& vRadius = VectorParam(pCommand);
            m_vPosition.x *= vRadius.x;
            m_vPosition.y *= vRadius.y;
            m_vPosition.z *= vRadius.z;
            m_vPosition += pAnchor->m_vPosition;
            break;
        }

        // ---- displacement (velocity): set -----------------------------------------------------------
        case 0x3A:
            m_vDisplacement = VectorParam(pCommand);
            break;
        case 0x3B:
            m_vDisplacement = TransformedBy(VectorParam(pCommand), m_matLocal);
            break;
        case 0x3C:
            m_vDisplacement = TransformedBy(VectorParam(pCommand), pSource->m_matLocal);
            break;
        case 0x3D:
            if (pPrev)
                m_vDisplacement = TransformedBy(VectorParam(pCommand), pPrev->m_matLocal);
            break;
        case 0x3E:
            m_vDisplacement = RandomConeVector(VectorParam(pCommand));
            break;
        case 0x3F:
            m_vDisplacement = RandomConeVector(VectorParam(pCommand));
            TransformPoint3Affine(&m_vDisplacement, &m_matLocal);
            break;
        case 0x40:
            m_vDisplacement = RandomConeVector(VectorParam(pCommand));
            TransformPoint3Affine(&m_vDisplacement, &pSource->m_matLocal);
            break;
        case 0x41:
            if (pPrev)
            {
                m_vDisplacement = RandomConeVector(VectorParam(pCommand));
                TransformPoint3Affine(&m_vDisplacement, &pPrev->m_matLocal);
            }
            break;

        // ---- displacement: add (forces) ---------------------------------------------------------------
        case 0x42:
            m_vDisplacement += VectorParam(pCommand);
            break;
        case 0x43:
            m_vDisplacement += TransformedBy(VectorParam(pCommand), m_matLocal);
            break;
        case 0x44:
            m_vDisplacement += TransformedBy(VectorParam(pCommand), pSource->m_matLocal);
            break;
        case 0x45:
            if (pPrev)
                m_vDisplacement += TransformedBy(VectorParam(pCommand), pPrev->m_matLocal);
            break;
        case 0x46:
            vScratch = RandomConeVector(VectorParam(pCommand));
            m_vDisplacement += vScratch;
            // BUG(CL-2056): no break - the local-frame cone force of 0x47 is added as well.
        case 0x47:
            vScratch = RandomConeVector(VectorParam(pCommand));
            TransformPoint3Affine(&vScratch, &m_matLocal);
            m_vDisplacement += vScratch;
            break;
        case 0x48:
            vScratch = RandomConeVector(VectorParam(pCommand));
            TransformPoint3Affine(&vScratch, &pSource->m_matLocal);
            m_vDisplacement += vScratch;
            break;
        case 0x49:
            if (pPrev)
            {
                vScratch = RandomConeVector(VectorParam(pCommand));
                TransformPoint3Affine(&vScratch, &pPrev->m_matLocal);
                m_vDisplacement += vScratch;
            }
            break;

        // ---- displacement: away from an anchor by the float parameter (towards it when negative) -----
        case 0x4A:
        case 0x4B:
        {
            CEFElement* pAnchor = pCommand->m_nCommandId == 0x4A ? pSource : pPrev;
            if (!pAnchor)
                break;
            vScratch = m_vPosition - pAnchor->m_vPosition;
            D3DXVec3Normalize(&vScratch, &vScratch);
            vScratch *= *static_cast<const float*>(pCommand->GetParameter0());
            m_vDisplacement += vScratch;
            break;
        }

        // ---- render settings -------------------------------------------------------------------------
        case 0x4C:
        {
            // The texture rectangle of the frame (left, top, width, height).
            const Vector4& rect = FrameParam<Vector4>(pCommand);
            m_fTexU = rect.x;
            m_fTexV = rect.y;
            m_fTexWidth = rect.z;
            m_fTexHeight = rect.w;
            break;
        }
        case 0x4D:
            m_vScale = FrameParam<D3DXVECTOR3>(pCommand);
            break;
        case 0x4E:
        {
            // A random point of the scale graph.
            const EFVectorBlend* pGraph = *static_cast<EFVectorBlend* const*>(pCommand->GetParameter0());
            pGraph->Evaluate(EFRandomFloat01(), &m_vScale);
            break;
        }
        case 0x4F:
            m_bNoZWrite = 1;
            m_dwDiffuse = FrameParam<DWORD>(pCommand);
            if (g_byEFAlpha != 0xFF)
            {
                DWORD dwAlpha = ((m_dwDiffuse >> 24) * g_byEFAlpha) >> 8;
                m_dwDiffuse = (m_dwDiffuse & 0x00FFFFFF) | (dwAlpha << 24);
            }
            break;
        case 0x50:
            m_matShapeRotation = MatrixParam(pCommand);
            break;
        case 0x51:
            m_matShapeRotVelocity = MatrixParam(pCommand);
            break;
        default:
            break;
        }
    }
}
