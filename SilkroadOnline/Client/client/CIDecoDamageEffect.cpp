#include "CIDecoDamageEffect.h"
#include "CICharactor.h"
#include "CICPlayer.h"                          // g_pLocalPlayer (0x00EEF5EC)
#include "CIGIDObject.h"
#include "CCObjAnimation.h"                     // the attacker's model (m_pAnimation->m_pAnim)
#include "CEntityManager.h"                     // g_pEntityManager: FindEntity
#include "CGEffSoundBody.h"                     // g_pSoundBody (0x0110AAD8): PlayDispatchedSound
#include "CGInterface.h"                        // g_pCGInterface (0x0110F80C): StartCameraTween
#include "CGlobalObj.h"                         // g_GlobalObj: the effect manager (inlined accessor 0xBBDBA0)
#include "CGame.h"                              // GetCurrentDisplayConfig (0x4F9CD0), g_Game.m_settings
#include "SDisplayConfig.h"
#include "SSkillEffectDef.h"
#include "SSkillResult.h"
#include "SPointLightParam.h"
#include "SCharLodData.h"
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "SEffectManagerView.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime / g_nFrameTickDelta

// --- foreign globals and unported callees (typed externs with their addresses) ---------------------------
// The skill decoration factory (data-section function pointer) and the skill action starter on it (free in
// the index).
extern CIEntity* (__cdecl* g_pfnCreateSkillDeco)();                                             // 0x110A820
extern void (__thiscall* StartSkillActionById)(CIEntity* pDeco, DWORD dwToken, CICharactor* pChar,
                                               DWORD dwEffectId, int nArg3, int nArg4, int nArg5); // 0xA54020
// CIDecoSkill::BeginSkillMovement (unported): start a skill motion of the decoration towards *pDest.
extern void (__thiscall* CIDecoSkill_BeginSkillMovement)(CIEntity* pSkill, WORD wMoveType,
                                                         const D3DXVECTOR3* pDest, float fSpeed,
                                                         float fElapsed);                         // 0xA51320
// 0xA47BF0 (index SpawnHitNumberEffect, free, cdecl; unported): the hit number of pResult over pVictim, and
// the "snd_blocking" cue of a blocked hit.
extern void SpawnHitNumberEffect(CICharactor* pVictim, const SSkillResult* pResult, int bAttackerNotCharacter,
                                 float fDelay);
extern BYTE g_bShowCharacterLabels;     // 0x00EC4B58  titles and names are drawn (also gates the hit numbers)

namespace
{
    // The ms of frame time after which the damage sound is played.
    const DWORD kSoundDelayMs = 100;

    // The character states InitializeDamageEffects enters by number (see CICharactor::TryEnterState).
    enum
    {
        STATE_DEAD      = 1,
        STATE_KNOCKBACK = 4,
        STATE_HIT       = 11,
    };
    // Bits of CICharactor::m_wActiveStates.
    const WORD kActiveStateFirst      = 0x01;   // state 0
    const WORD kActiveStatesMoveFlags = 0x30;   // states 4 and 5

    // The skill motion the push result (SSkillResult::TYPE_PUSH) starts: client side effect 29, speed 250.
    const DWORD kPushEffectId = 0x8000001D;
    const float kPushSpeed    = 250.0f;
    const float kPushElapsed  = -1.0f;

    // The action delay (ms) of a player victim that was hit.
    const int kPlayerHitActionDelayMs = 5000;

    // The victim distance under which its hit number is shown without the local player being the attacker.
    const double kHitNumberDistance = 200.0;

    // The inline test of 0x504ED0 on the record's type word: a player character (bionic, TypeID1 1,
    // TypeID2 1).
    bool IsPlayerRecord(const SObjectDefinition* pRecord)
    {
        return pRecord->Bionic() && pRecord->GetTID1() == 1 && pRecord->GetTID2() == 1;
    }
}

// 0xA49020
CIDecoDamageEffect::CIDecoDamageEffect()
{
    // The CIDeco base ctor (0xA47C80) runs first, then the vptr and the empty effect list (head node from the
    // pool, size 0).
    m_dwSoundPlayed = 0;
    m_byHitFlags    = 0;
}

// 0xA48F20
CIDecoDamageEffect::~CIDecoDamageEffect()
{
    // The vptr is set, the effect list cleared and its head node freed (the member destructor), then
    // ~CIDeco runs. The running effects are not released (exact).
}

// 0xA49290
void CIDecoDamageEffect::InitializeDamageEffects(const SSkillEffectDef* pSkillRow, CICharactor* pAttacker,
                                                 CICharactor* pVictim, const LString* pEffectFile,
                                                 const SSkillResult* pResult, int nSoundParam, int nSoundMode,
                                                 int bCharacterHitEffect, const D3DXVECTOR3* pEffectPos)
{
    m_dwSoundMode = nSoundMode;
    m_byHitFlags  = pResult->byFlags;
    if (pAttacker)
        m_dwAttackerId = pAttacker->m_dwEntityId;
    m_dwVictimId   = pVictim->m_dwEntityId;
    m_dwSoundParam = nSoundParam;

    bool bAttackerIsCharacter = pAttacker && pAttacker->IsKindOf(&g_CICharactorRuntimeClass);
    if (pResult->byType == SSkillResult::TYPE_NO_DAMAGE)
        bCharacterHitEffect = 0;

    if (GetCurrentDisplayConfig()->current.byEffectDetail)
    {
        if (pEffectFile && pAttacker)
        {
            pVictim->m_byUnknown441 = pResult->byFlags;

            // The list element: the engine effect plus its fixed start values (the rest stays unset, as in
            // the original). The victim's own effect below reuses the same record.
            SActiveEffect effect;
            effect.dw0C       = 0;
            effect.awParam[0] = 255;
            effect.awParam[2] = 255;
            effect.awParam[1] = 255;
            effect.awParam[3] = 0;
            effect.dwFlag18   = 1;
            effect.fValue1C   = 1.0f;
            effect.byFlag30   = 0;

            SEffectManagerView* pEffects = g_GlobalObj.GetEffectManager();
            pEffects->vfptr->CreateEffect(pEffects, pEffectFile, &effect.pEffect);

            // The attacker's model transform; the effect origin goes into its translation row.
            D3DXMATRIX matTransform =
                *static_cast<const D3DXMATRIX*>(pAttacker->m_pAnimation->m_pAnim->GetTransform());
            D3DXVECTOR3 vOrigin;
            if (pEffectPos)
                vOrigin = *pEffectPos;
            else
                pVictim->ComputeEffectOrigin(&pAttacker->m_vWorldPos, &vOrigin);
            matTransform._41 = vOrigin.x;
            matTransform._42 = vOrigin.y;
            matTransform._43 = vOrigin.z;
            effect.pEffect->vfptr->SetTransform(effect.pEffect, &matTransform);
            m_listEffects.push_back(effect);

            if (pSkillRow)
            {
                // The skill row's light record (SSkillLight) is the point-light parameter record
                // StartColorEffect reads (SPointLightParam): the same record under two names.
                const SPointLightParam* pLight = reinterpret_cast<const SPointLightParam*>(pSkillRow->pLight);
                pVictim->StartColorEffect(&vOrigin, pLight);
                if (bAttackerIsCharacter)
                    pAttacker->StartColorEffect(&vOrigin, pLight);
            }

            if (bCharacterHitEffect)
            {
                // The victim's own hit effect of its character record (two files, picked by a client option).
                const LString* pHitEffectFile = g_Game.m_settings.byLoginOption12E
                                                    ? pVictim->m_pLodData->pHitEffectFile
                                                    : pVictim->m_pLodData->pHitEffectFile2;
                if (pHitEffectFile)
                {
                    effect.dw0C = 0;
                    pEffects = g_GlobalObj.GetEffectManager();
                    pEffects->vfptr->CreateEffect(pEffects, pHitEffectFile, &effect.pEffect);
                    if (pEffectPos)
                        vOrigin = *pEffectPos;
                    else
                        pVictim->ComputeEffectOrigin(&pAttacker->m_vWorldPos, &vOrigin);
                    matTransform._41 = vOrigin.x;
                    matTransform._42 = vOrigin.y;
                    matTransform._43 = vOrigin.z;
                    effect.pEffect->vfptr->SetTransform(effect.pEffect, &matTransform);
                    m_listEffects.push_back(effect);
                }
            }
        }
    }

    if (pResult->byType == SSkillResult::TYPE_KNOCKBACK)
    {
        pVictim->m_movement.BeginMoveToPosition(pResult->wKnockRegion, &pResult->vKnockPos);
        pVictim->TryEnterState(STATE_KNOCKBACK, 0);
    }
    else if (pResult->byType == SSkillResult::TYPE_PUSH)
    {
        // A skill decoration with the client side effect 29 pushes the victim towards the push position.
        CIEntity* pSkillDeco = g_pfnCreateSkillDeco();
        StartSkillActionById(pSkillDeco, 0, pVictim, kPushEffectId, 0, 0, 0);
        CIDecoSkill_BeginSkillMovement(pSkillDeco, pResult->wPushRegion, &pResult->vPushPos, kPushSpeed,
                                       kPushElapsed);
        pVictim->AddAttachedEntity(pSkillDeco);
    }

    // The camera tweens when the local player is the attacker.
    if (pAttacker && pAttacker == g_pLocalPlayer)
    {
        if (pResult->byFlags & SSkillResult::FLAG_CRITICAL)
        {
            if (g_pLocalPlayer->m_byVisibilityMode == 1)
                g_pCGInterface->StartCameraTween(0, 200, 500, 25);
            else
                g_pCGInterface->StartCameraTween(0, 50, 500, 20);
        }
        else if (g_pLocalPlayer->m_byVisibilityMode == 1)
        {
            g_pCGInterface->StartCameraTween(0, 50, 500, 20);
        }
    }

    if (pResult->byType != SSkillResult::TYPE_NO_DAMAGE)
        pVictim->AddHealth(-pResult->nDamage);

    if (pVictim->m_wActiveStates & kActiveStateFirst)
    {
        if (pResult->byKilled)
        {
            pVictim->TryEnterState(STATE_DEAD, 0);
            if (!(pVictim->m_wActiveStates & kActiveStatesMoveFlags))
                pVictim->m_movement.ClearMovementState();
        }
        else if (pResult->byType != SSkillResult::TYPE_BLOCK && pResult->byType != SSkillResult::TYPE_NO_DAMAGE)
        {
            if (IsPlayerRecord(pVictim->m_pCharRecord))
                pVictim->SetActionDelay(kPlayerHitActionDelayMs);
            if (pResult->nDamage)
                pVictim->TryEnterState(STATE_HIT, 0);
        }

        if (pVictim->m_bVisible && (pVictim->m_fDistanceToPlayer < kHitNumberDistance || pAttacker == g_pLocalPlayer))
        {
            if (g_bShowCharacterLabels)
                SpawnHitNumberEffect(pVictim, pResult, !bAttackerIsCharacter, 0.0f);
        }
    }
}

// 0xA49780
int CIDecoDamageEffect::PlayDamageSound()
{
    int nResult;
    m_dwSoundPlayed = 1;
    if (m_dwSoundMode == 0)
    {
        CIEntity* pAttacker = g_pEntityManager->FindEntity(m_dwAttackerId);
        nResult = (int)pAttacker;
        if (pAttacker)
        {
            if (m_byHitFlags & SSkillResult::FLAG_CRITICAL)
            {
                nResult = g_pSoundBody->PlayDispatchedSound(L"snd_cridmg", static_cast<CIGIDObject*>(pAttacker),
                                                            m_dwSoundParam);
                if (!nResult)
                    nResult = g_pSoundBody->PlayDispatchedSound(L"snd_dmg", static_cast<CIGIDObject*>(pAttacker),
                                                                m_dwSoundParam);
            }
            else
            {
                nResult = g_pSoundBody->PlayDispatchedSound(L"snd_dmg", static_cast<CIGIDObject*>(pAttacker),
                                                            m_dwSoundParam);
            }
        }
    }
    else
    {
        CIEntity* pVictim = g_pEntityManager->FindEntity(m_dwVictimId);
        nResult = (int)pVictim;
        if (pVictim)
            nResult = g_pSoundBody->PlayDispatchedSound(L"snd_ddmg", static_cast<CIGIDObject*>(pVictim),
                                                        m_dwSoundParam);
    }
    return nResult;
}

// 0xA49820 (slot 14)
int CIDecoDamageEffect::IsRunning()
{
    if (!m_dwSoundPlayed)
    {
        m_dwElapsedTime += g_dwElapsedTime;
        if (m_dwElapsedTime > kSoundDelayMs)
            PlayDamageSound();
    }

    if (m_listEffects.empty())
        return 0;

    for (LList<SActiveEffect>::Type::iterator it = m_listEffects.begin(); it != m_listEffects.end(); )
    {
        SEffectInstanceView* pEffect = it->pEffect;
        pEffect->vfptr->SetAlpha(pEffect, 255);
        if (pEffect->vfptr->Update(pEffect, g_nFrameTickDelta))
        {
            ++it;
        }
        else
        {
            pEffect->vfptr->Release(pEffect);
            it = m_listEffects.erase(it);
        }
    }
    return 1;
}

// 0xA496E0 (slot 15)
void CIDecoDamageEffect::Draw()
{
    for (LList<SActiveEffect>::Type::iterator it = m_listEffects.begin(); it != m_listEffects.end(); ++it)
        it->pEffect->vfptr->Render(it->pEffect);
}
