#include "DecoEffectPlacement.h"
#include "ICompoundObj.h"
#include "CCObjAnimation.h"
#include "CICharactor.h"
#include "CICMonster.h"                         // g_CICMonsterRuntimeClass (0x00EF1A84)
#include "CICPlayer.h"                          // g_CICPlayerRuntimeClass (0x00EF1B44)
#include "CEntityManager.h"                     // g_pEntityManager: FindEntity (0x517250)
#include "CGame.h"                              // GetCurrentDisplayConfig (0x4F9CD0)
#include "SDisplayConfig.h"
#include "CGlobalObj.h"                         // g_GlobalObj: the effect manager (accessor 0xBBDBA0)
#include "SEffectManagerView.h"
#include "SEffectInstanceView.h"
#include "SSkillEffectTarget.h"
#include "SGWndRuntimeClass.h"

namespace
{
    // The effect detail options (SDisplayQuality::byEffectDetail).
    enum { EFFECTS_NONE = 0, EFFECTS_SOME = 1 };
    // The scale modes of CreateScaledEntityEffect.
    enum { SCALE_BY_HEIGHT = 1, SCALE_BY_MODEL = 2 };
    // The ride's node offset: doubled and taken at 70 %.
    const float kRideOffsetScale = 2.0f * 0.7f;
}

// 0xA50DC0
bool ShouldDisplayEntityEffect(BYTE byDisplay, DWORD dwEntityId)
{
    if (byDisplay == EFFECTS_NONE)
        return false;
    if (byDisplay != EFFECTS_SOME)
        return true;
    // BUG(CL-1968): an id the manager does not know is tested through a NULL entity.
    CIEntity* pEntity = g_pEntityManager->FindEntity(dwEntityId);
    return pEntity->IsExactKindOf(&g_CICMonsterRuntimeClass) || pEntity->IsExactKindOf(&g_CICPlayerRuntimeClass);
}

// 0xA51120
SEffectInstanceView* CreateScaledEntityEffect(const LString* pFile, BYTE byScaleMode, CICharactor* pOwner)
{
    const BYTE byDisplay = GetCurrentDisplayConfig()->current.byEffectDetail;
    if (pOwner && !ShouldDisplayEntityEffect(byDisplay, pOwner->m_dwEntityId))
        return NULL;

    SEffectInstanceView* pEffect = NULL;
    SEffectManagerView* pEffects = g_GlobalObj.GetEffectManager();
    pEffects->vfptr->CreateEffect(pEffects, pFile, &pEffect);
    if (!pEffect || !pOwner)
        return pEffect;

    if (byScaleMode == SCALE_BY_HEIGHT)
    {
        pEffect->vfptr->SetScale(pEffect, pOwner->GetScaledHeight());
    }
    else if (byScaleMode == SCALE_BY_MODEL)
    {
        if (pOwner->m_fUnknown44C == 0.0f)
            pEffect->vfptr->SetScale(pEffect, pOwner->m_fScale);
        else
            pEffect->vfptr->SetScale(pEffect, pOwner->m_fScale * pOwner->m_fUnknown44C);
    }
    return pEffect;
}

// 0xA4A140
D3DXVECTOR3* ComputeAttachWorldPosition(CICharactor* pOwner, const SSkillEffectTarget* pTarget, WORD* pwRegion,
                                        D3DXVECTOR3* pvPosition, int bUseRide, float fScale)
{
    D3DXMATRIX  matNode;
    D3DXVECTOR3 vOffset(0.0f, 0.0f, 0.0f);
    float       fModelHeight;
    for (;;)
    {
        ICompoundObj* pModel = pOwner->m_pAnimation->m_pAnim;
        CICharactor*  pRide  = pOwner->GetRideObject();
        ICompoundObj* pPlacedModel = (pRide && bUseRide) ? pRide->m_pAnimation->m_pAnim : pModel;
        matNode = *static_cast<const D3DXMATRIX*>(pPlacedModel->GetTransform());
        fModelHeight = matNode._42;
        matNode._41 = matNode._42 = matNode._43 = 0.0f;

        if (pTarget->pOffset)
        {
            // Without a scale: the height on a ride, else the model scale (only for a character with a model
            // record).
            float fUsedScale = fScale;
            bool bPlain = !bUseRide;
            if (fScale <= 0.0f && pOwner->m_pLodData)
            {
                if (!bUseRide)
                    fScale = pOwner->m_fScale;
                else
                    fScale = pOwner->GetConfiguredHeight() + pOwner->GetScaledHeight();
                fUsedScale = fScale;
            }
            D3DXVECTOR3 vScaled = *pTarget->pOffset * fUsedScale;
            if (!bPlain)
                vScaled *= kRideOffsetScale;
            D3DXVec3TransformCoord(&vOffset, &vScaled, &matNode);   // 0x410C30
        }

        if (!pTarget->pName)
            break;
        const D3DXMATRIX* pNode = static_cast<const D3DXMATRIX*>(pModel->FindNodeTransform(*pTarget->pName));
        if (pNode)
        {
            matNode = *pNode * matNode;
            break;
        }
        // The node is not on this model: try the ride.
        pRide = pOwner->GetRideObject();
        if (!pRide)
            break;
        if (fScale <= 0.0f && pOwner->m_pLodData)
        {
            if (!bUseRide)
                fScale = pOwner->m_fScale;
            else
                fScale = pOwner->GetConfiguredHeight() + pOwner->GetScaledHeight();
        }
        pOwner = pRide;
    }

    if (pTarget->pOffset)
    {
        matNode._41 += vOffset.x;
        matNode._42 += vOffset.y;
        matNode._43 += vOffset.z;
    }
    *pwRegion = pOwner->m_wRegionId;
    pvPosition->x = pOwner->m_vLocalPos.x + matNode._41;
    pvPosition->y = pOwner->m_vLocalPos.y + matNode._42;
    pvPosition->z = pOwner->m_vLocalPos.z + matNode._43;
    // The height is taken relative to the placed model's own height.
    pvPosition->y = fModelHeight - pOwner->m_vLocalPos.y + pvPosition->y;
    return pvPosition;
}
