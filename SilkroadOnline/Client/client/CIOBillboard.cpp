#include "CIOBillboard.h"
#include "SGWndRuntimeClass.h"
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "CGFXVideo3d.h"                        // g_pCamera (0x0110F7EC): ProjectVertices
#include <new>                                  // placement new
#include <string.h>                             // memset
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree

// 0x0110AA98 (registered at 0xD77970): "CIOBillboard", sizeof 0x170, base CIObject.
SGWndRuntimeClass g_CIOBillboardRuntimeClass("CIOBillboard", CIOBillboard::CreateObject, CIOBillboard::DestroyObject,
                                             &g_CIObjectRuntimeClass, sizeof(CIOBillboard), 0);

namespace
{
    // The rhw of the screen-space corners (flt_E1B7FC).
    const float kScreenRhw = 0.1f;

    // The draw: two triangles (a fan over the four corners).
    const UINT kQuadTriangles = 2;
}

// 0xA62E90
CIOBillboard::CIOBillboard()
{
    // The CIObject base ctor (0x9C4860) runs first, then both vptrs and the empty element vector.
    m_vScale.x = 1.0f;
    m_vScale.y = 1.0f;
    m_vScale.z = 1.0f;
    m_vOrigin.z = 0.0f;
    m_vOrigin.y = 0.0f;
    m_vOrigin.x = 0.0f;
    m_dw150     = 0;
    m_dwColor   = 0xFFFFFFFF;
    SetVertexFormat(FVF_XYZRHW_TEX1);
}

// 0xA62500
CIOBillboard::~CIOBillboard()
{
    // Both vptrs are set to CIOBillboard's tables, the element vector's buffer is freed and its pointers
    // cleared (the member destructor), then ~CIObject (0x9C4980) runs.
}

// 0xA62F40
CIOBillboard* CIOBillboard::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIOBillboard));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIOBillboard();
}

// 0xA62320
void CIOBillboard::DestroyObject(CIOBillboard* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction,
    // then MemCacheFree of the block (0xA62590).
    if (pObject)
    {
        pObject->~CIOBillboard();
        MemCacheFree(pObject);
    }
}

// 0xA62570 (slot 0)
void* CIOBillboard::GetClassMetadataAddress()
{
    return &g_CIOBillboardRuntimeClass;
}

// 0xA62580 (slot 1)
int CIOBillboard::GetClassMetadataValue()
{
    return (int)g_CIOBillboardRuntimeClass.pParent;
}

// 0xA626F0
void CIOBillboard::UpdateBillboardElements()
{
    for (LVector<SBillboardElement>::Type::iterator it = m_elements.begin(); it != m_elements.end(); ++it)
    {
        float fOffsetX = it->fOffsetX;
        it->vPosition = m_vOrigin;
        it->vPosition.x = fOffsetX * m_vScale.x + it->vPosition.x;
        it->vPosition.y = it->fOffsetY * m_vScale.y + it->vPosition.y;
        it->fScaledWidth  = it->fWidth * m_vScale.x;
        it->fScaledHeight = it->fHeight * m_vScale.y;
    }
}

// 0xA62790
void CIOBillboard::SetVertexFormat(DWORD dwFormat)
{
    m_dwFVF = dwFormat;
    UpdateBillboardElements();

    if (dwFormat == FVF_XYZ_TEX1)
    {
        aXyz[0].u = 0.0f;
        aXyz[0].v = 0.0f;
        aXyz[1].u = 1.0f;
        aXyz[1].v = 0.0f;
        aXyz[2].u = 1.0f;
        aXyz[2].v = 1.0f;
        aXyz[3].u = 0.0f;
        aXyz[3].v = 1.0f;
    }
    else if (dwFormat == FVF_XYZRHW_TEX1)
    {
        aXyzRhw[0].rhw = kScreenRhw;
        aXyzRhw[0].u   = 0.0f;
        aXyzRhw[0].v   = 0.0f;
        aXyzRhw[1].rhw = kScreenRhw;
        aXyzRhw[1].u   = 1.0f;
        aXyzRhw[1].v   = 0.0f;
        aXyzRhw[2].rhw = kScreenRhw;
        aXyzRhw[2].u   = 1.0f;
        aXyzRhw[2].v   = 1.0f;
        aXyzRhw[3].rhw = kScreenRhw;
        aXyzRhw[3].u   = 0.0f;
        aXyzRhw[3].v   = 1.0f;
    }
}

// 0xA62860 (slot 18)
char CIOBillboard::RenderBillboard()
{
    D3DXVECTOR3 vPos;       // the world position (FVF_XYZ_TEX1) or its screen projection (FVF_XYZRHW_TEX1)
    D3DXVECTOR3 vRight;     // the camera's right axis in world space (FVF_XYZ_TEX1)
    D3DXVECTOR3 vNegUp;     // the camera's down axis in world space (FVF_XYZ_TEX1)

    if (m_dwFVF == FVF_XYZ_TEX1)
    {
        vPos = m_vWorldPos;

        // The view matrix last given to the device (the identity first, then the copy, as the original).
        D3DMATRIX matView;
        memset(&matView, 0, sizeof(matView));
        matView._11 = 1.0f;
        matView._22 = 1.0f;
        matView._33 = 1.0f;
        matView._44 = 1.0f;
        matView = g_RStateMgr.m_pTransformCache->matView;

        vRight.x = matView._11;
        vRight.y = matView._21;
        vRight.z = matView._31;
        vNegUp.x = -matView._12;
        vNegUp.y = -matView._22;
        vNegUp.z = -matView._32;
    }
    else if (m_dwFVF == FVF_XYZRHW_TEX1)
    {
        D3DXVECTOR3 vWorld = m_vWorldPos;
        g_pCamera->ProjectVertices(false, &vPos, NULL, &vWorld, 1);   // video slot 33
        if (vPos.z <= 0.0f)
            return 0;
        if (vPos.z >= 1.0f)
            return 0;
    }

    if (m_dwFVF == FVF_XYZ_TEX1)
    {
        g_RStateMgr.SetFVF(FVF_XYZ_TEX1);

        for (LVector<SBillboardElement>::Type::iterator it = m_elements.begin(); it != m_elements.end(); ++it)
        {
            // The quad: the element's world position, then right by its width and down by its height.
            float fX = it->vPosition.x + vPos.x;
            float fY = it->vPosition.y + vPos.y;
            float fZ = it->vPosition.z + vPos.z;
            aXyz[0].x = fX;
            aXyz[0].y = fY;
            aXyz[0].z = fZ;
            aXyz[1].x = fX;
            aXyz[1].y = fY;
            aXyz[1].z = fZ;

            float fWidth  = it->fScaledWidth;
            float fRightX = vRight.x * fWidth;
            float fRightY = vRight.y * fWidth;
            float fRightZ = vRight.z * fWidth;
            aXyz[1].x = aXyz[1].x + fRightX;
            aXyz[1].y = aXyz[1].y + fRightY;
            aXyz[1].z = aXyz[1].z + fRightZ;
            aXyz[2].x = aXyz[1].x;
            aXyz[2].y = aXyz[1].y;
            aXyz[2].z = aXyz[1].z;

            float fHeight = it->fScaledHeight;
            float fDownX  = vNegUp.x * fHeight;
            float fDownY  = vNegUp.y * fHeight;
            float fDownZ  = vNegUp.z * fHeight;
            aXyz[2].x = aXyz[2].x + fDownX;
            aXyz[2].y = aXyz[2].y + fDownY;
            aXyz[2].z = aXyz[2].z + fDownZ;
            aXyz[3].x = aXyz[0].x;
            aXyz[3].y = aXyz[0].y;
            aXyz[3].z = aXyz[0].z;
            aXyz[3].x = aXyz[3].x + fDownX;
            aXyz[3].y = fDownY + aXyz[3].y;
            aXyz[3].z = aXyz[3].z + fDownZ;

            g_RStateMgr.SetTexture(0, it->pTextureFirst);
            g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, m_dwColor & 0xFF000000);
            g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, kQuadTriangles, aXyz, sizeof(SBillboardVertexXYZ));

            g_RStateMgr.SetTexture(0, it->pTextureSecond);
            g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, m_dwColor);
            g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, kQuadTriangles, aXyz, sizeof(SBillboardVertexXYZ));
        }
        return 1;
    }

    if (m_dwFVF == FVF_XYZRHW_TEX1)
    {
        g_RStateMgr.SetFVF(FVF_XYZRHW_TEX1);

        for (LVector<SBillboardElement>::Type::iterator it = m_elements.begin(); it != m_elements.end(); ++it)
        {
            // The axis aligned quad at the projected position: right by its width, down by its height.
            float fX = vPos.x + it->vPosition.x;
            float fY = it->vPosition.y + vPos.y;
            float fZ = it->vPosition.z + vPos.z;
            aXyzRhw[1].x = fX;
            aXyzRhw[1].y = fY;
            aXyzRhw[0].x = fX;
            aXyzRhw[0].y = fY;
            aXyzRhw[1].z = fZ;
            aXyzRhw[0].z = fZ;
            aXyzRhw[1].x = it->fScaledWidth + aXyzRhw[1].x;
            aXyzRhw[2].x = aXyzRhw[1].x;
            aXyzRhw[2].y = aXyzRhw[1].y;
            aXyzRhw[2].z = aXyzRhw[1].z;
            aXyzRhw[3].x = fX;
            aXyzRhw[3].y = fY;
            aXyzRhw[3].z = fZ;
            aXyzRhw[2].y = aXyzRhw[2].y + it->fScaledHeight;
            aXyzRhw[3].y = aXyzRhw[3].y + it->fScaledHeight;

            g_RStateMgr.SetTexture(0, it->pTextureFirst);
            g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, m_dwColor & 0xFF000000);
            g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, kQuadTriangles, aXyzRhw, sizeof(SBillboardVertexXYZRHW));

            g_RStateMgr.SetTexture(0, it->pTextureSecond);
            g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, m_dwColor);
            g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, kQuadTriangles, aXyzRhw, sizeof(SBillboardVertexXYZRHW));
        }
    }
    return 1;
}
