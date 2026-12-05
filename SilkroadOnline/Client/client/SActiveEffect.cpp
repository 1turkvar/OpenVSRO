#include "SActiveEffect.h"
#include "SSkillEffectPhase.h"
#include "SSkillEffectTarget.h"
#include "ICompoundObj.h"
#include "CEntityManager.h"                     // g_pEntityManager: FindEntity / DeferEntityRemoval
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime (0x0110F7FC), g_nFrameTickDelta (0x0110F7F4)

// --- unported callees ---------------------------------------------------------------------------------------
// 0x9EC9A0 (index RandomInRange, free, cdecl; unported): nMin + rand() % (nMax - nMin), nMin for an empty range.
extern int RandomInRange(int nMin, int nMax);

// 0xA481F0
void SActiveEffect::StartRandomizedFade()
{
    wRandomValue = (WORD)RandomInRange(pPhase->wColumn12, pPhase->wColumn14);
    FadeIn(pPhase->wColumn0A);
}

// 0xA48690
int SActiveEffect::FadeOutAll()
{
    FadeOut(pPhase->wColumn0A);
    if (pChildren)
    {
        for (LVector<SEffectSlot>::Type::iterator it = pChildren->begin(); it != pChildren->end(); ++it)
            it->FadeOut(pPhase->wColumn0A);
    }
    return 0;
}

// 0xA48700
void SActiveEffect::StopChildEffects()
{
    if (!pChildren)
        return;
    for (LVector<SEffectSlot>::Type::iterator it = pChildren->begin(); it != pChildren->end(); ++it)
    {
        if (it->pEffect)
            it->pEffect->vfptr->SetLoop(it->pEffect, 0);
    }
}

// 0xA48760
int SActiveEffect::UpdateChildEffects()
{
    if (!pChildren)
        return 0;

    int bRunning = 0;
    for (LVector<SEffectSlot>::Type::iterator it = pChildren->begin(); it != pChildren->end(); ++it)
    {
        SEffectSlot& child = *it;
        if (!child.fade.bDone)
        {
            child.fade.Update(g_fElapsedTime);
            if (child.pEffect)
                child.pEffect->vfptr->SetAlpha(child.pEffect, (BYTE)child.fade.wAlpha);
            if (child.fade.bDone)
            {
                // Faded out: the effect is released.
                if (child.pEffect)
                {
                    child.pEffect->vfptr->Release(child.pEffect);
                    child.pEffect = NULL;
                }
                continue;
            }
        }
        if (!child.pEffect)
            continue;

        if (pModel)
        {
            D3DXMATRIX matTransform;
            D3DXMatrixIdentity(&matTransform);
            ComputeAttachedEffectTransform(pModel, child.pTarget, &matTransform);
            child.pEffect->vfptr->SetTransform(child.pEffect, &matTransform);
        }
        if (child.pEffect->vfptr->Update(child.pEffect, g_nFrameTickDelta))
            bRunning = 1;
        else
            child.pEffect = NULL;   // the effect ended (not released here)
    }
    return bRunning;
}

// 0xA48890
void SActiveEffect::RenderChildEffects()
{
    if (!pChildren)
        return;
    for (LVector<SEffectSlot>::Type::iterator it = pChildren->begin(); it != pChildren->end(); ++it)
    {
        if (it->pEffect)
            it->pEffect->vfptr->Render(it->pEffect);
    }
}

// 0xA488F0
void SActiveEffect::ClearChildEffects()
{
    if (dwEntityId)
    {
        // BUG(CL-1963): the entity is removed without checking that it still exists.
        g_pEntityManager->DeferEntityRemoval(g_pEntityManager->FindEntity(dwEntityId));
        dwEntityId = 0;
    }
    if (pChildren)
    {
        for (LVector<SEffectSlot>::Type::iterator it = pChildren->begin(); it != pChildren->end(); ++it)
        {
            if (it->pEffect)
                it->pEffect->vfptr->Release(it->pEffect);
        }
        delete pChildren;   // the vector's buffer (0x402AE0), then the vector object (free)
        pChildren = NULL;
    }
}

// 0xA4BC60
void SActiveEffect::EnsureChildStorage()
{
    if (!pChildren)
        pChildren = new LVector<SEffectSlot>::Type;   // operator new(0x10); NULL when it fails
}
