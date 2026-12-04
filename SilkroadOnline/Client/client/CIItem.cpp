#include "NavMesh_new/RegionManagerBody.h"   // IRegionManager / g_pRegionManager (winsock2.h before windows.h)
#include "SGWndRuntimeClass.h"
#include "CIItem.h"
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s
#include <wchar.h>                              // wcslen
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "EngineCommon/EngineMath.h"            // Vector3
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "StringConvert.h"                      // MultiToLWString
#include "CCObjAnimation.h"                     // the models
#include "ICompoundObj.h"                       // the engine model (position, mod set)
#include "CPrimSound.h"                         // IPrimSound (m_pSound)
#include "IResourceMgr.h"                       // DestroySoundInterface
#include "CICharactor.h"                        // the picker's state bits
#include "CICPlayer.h"                          // g_pLocalPlayer (owner test)
#include "CDropItemManager.h"                   // g_DropItemManager
#include "Data/SObjectDefinition.h"             // m_pRefObj / the type word
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "CGFXVideo3d.h"                // g_pCamera (the video object)
#include "SSoundManagerView.h"

// --- statics of the item source file (initialized by the dynamic initializers 0xD76640 / 0xD76680) -----
namespace
{
    // 0xEC4F54: the model of a gold pile once it has landed.
    const LString s_strGoldPileModel("res\\item\\etc\\drop_ch_money_ing.bsr");
    // 0xEC4F70: the mod set a firework shot activates on its model.
    const LString s_strFireworkSpray("firework_spray");
    // 0xEC5000 / 0xEC501C: the small firework sounds (the other firework sounds of the same
    // initializer, 0xEC4F90 .. 0xEC4FE4 and 0xEC5038, have no reader in the class).
    const LString s_strSmallFireworkShot("prim\\snd\\firework\\smallfirework_shot.wav");
    const LString s_strSmallFireworkExplosion("prim\\snd\\firework\\smallfirework_explosion.wav");
}

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// The runtime-class record and class id of CIItem (data of the class registration).
// 0x00EF1C28 (registered at 0xD767F0): "CIItem", sizeof 0x2AC, base CIGIDObject.
SGWndRuntimeClass g_CIItemRuntimeClass("CIItem", CIItem::CreateObject, CIItem::DestroyObject,
                                       &g_CIGIDObjectRuntimeClass, sizeof(CIItem), 0);
extern SGWndRuntimeClass g_CICharactorRuntimeClass;   // 0x00EF1A5C  CICharactor
extern SGWndRuntimeClass g_CIDecoDisappearRuntimeClass;   // 0x0110A790  CIDecoDisappear (fade-out)
// Item names are shown near the player (a key toggles it; cleared with the interface focus).
extern BYTE  g_bShowItemNames;           // 0x00EEF5F5
// The text table (unported).
extern char  g_nameTextTable;            // 0x00EEDE90

class CEntityManager;
extern CEntityManager* g_pEntityManager; // 0x0110F7D8

// The resource manager root (CGlobalObj member getter 0xBC1020 through the thunk 0xBBDA50).
extern char g_resourceManagerRoot;                                                              // 0x01112FB0
extern void* (__thiscall* ResManager_GetMember28)(void* root);                                  // 0xBC1020

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------
extern CIEntity* (__thiscall* CEntityManager_CreateEntity)(CEntityManager* pManager, const void* pRuntimeClass,
                                                           void* pCreateParam);                 // 0xBA36D0
extern void (__thiscall* CEntityManager_DeferEntityRemoval)(CEntityManager* pManager, CIEntity* pEntity); // 0xBA3770
extern CIEntity* (__thiscall* FindMappedValueById)(CEntityManager* pManager, DWORD dwEntityId);  // 0x517250
// CIDecoDisappear: fade the entity dwTargetEntityId out over fSeconds.
extern void (__thiscall* SetFadeFromFull)(CIEntity* pDisappear, DWORD dwTargetEntityId, float fSeconds); // 0xA49970
// CMsgStreamBuffer: read a WORD-length-prefixed narrow string into pOut (not yet declared on the class).
extern void (__thiscall* MsgStream_ReadStringW16)(CMsgStreamBuffer* pMsg, LString* pOut);      // 0x4F7A70
// The text table lookups (free; receiver = the table).
extern const LWString* (__thiscall* TextTable_GetText)(void* pTable, const wchar_t* pszKey);    // 0x8C9C30
extern const LWString* (__thiscall* GetTextByAnsiKey)(void* pTable, const LWString* pKey);      // 0x8C9BB0
// The embedded CGFontTexture of the name label (unported).
extern void (__thiscall* CGFontTexture_SetAllColorSlots)(void* font, DWORD dwColor);            // 0x8B2B70
extern void (__thiscall* CGFontTexture_SetTextWithDefaultFont)(void* font, const LWString* pText); // 0x8B3BD0
extern void (__thiscall* CGFontTexture_RenderBackground)(void* font, const D3DXVECTOR3* pScreen, int nAlpha); // 0x8B4D90

namespace
{
    const int    kAnimEventDropEnded     = 100;
    const DWORD  kShowModelDelayMs       = 1;
    const float  kDespawnFadeSeconds     = 1.5f;
    const float  kDisappearFadeSeconds   = 1.8f;
    const float  kNameLabelDistance      = 300.0f;   // flt_D85224
    const double kNameLabelHeight        = 5.0;      // dbl_D81950
    const int    kNameLabelAlpha         = 255;
    const DWORD  kOtherOwnerNameColor    = 0xFF72BFFF;
    const float  kDropSoundVolume        = 0.2f;     // flt_DA95F8
    const float  kFireworkSoundVolume    = 0.7f;     // flt_D82F04
    const double kFireworkRise           = 100.0;    // dbl_E1B7D8: each shot raises the bounds top
    const int    kFireworkShotCount      = 5;        // more than this many shots end the show
    const DWORD  kFireworkExplosionMs    = 700;
    const DWORD  kFireworkDisappearMs    = 2000;
    const BYTE   kDropSourceColored      = 1;
    const wchar_t s_szDropSound[]        = L"snd_dropitem";
    const wchar_t s_szGoldText[]         = L"UIIT_STT_GOLD";   // off_D9209C
    const int    kNameBufferChars        = 128;
    const int    kOwnerBufferChars       = 32;

    // The item kinds of ReadSpawnData's type tests (inlined in the original).
    // Gold (TypeID 3/3/5, TypeID4 not 1).
    bool IsGold(const SObjectDefinition* pRec)
    {
        return !pRec->Bionic() && pRec->GetTID1() == 3 && pRec->GetTID2() == 3 && pRec->GetTID3() == 5
            && pRec->GetTID4() != 1;
    }
    // Items carrying an owner name (TypeID 3/3/8 or 3/3/9).
    bool HasOwnerName(const SObjectDefinition* pRec)
    {
        return !pRec->Bionic() && pRec->GetTID1() == 3 && pRec->GetTID2() == 3
            && (pRec->GetTID3() == 8 || pRec->GetTID3() == 9);
    }

    IResourceMgr* GetResourceMgr()
    {
        return static_cast<IResourceMgr*>(ResManager_GetMember28(&g_resourceManagerRoot));
    }

    void PlaySoundAtItem(const LString* pName, const D3DXVECTOR3& vWorldPos, float fVolume)
    {
        Vector3 vPos;
        vPos.x = vWorldPos.x;
        vPos.y = vWorldPos.y;
        vPos.z = vWorldPos.z;
        g_pSoundManager->vfptr->PlaySoundAt(g_pSoundManager, pName, &vPos, fVolume);
    }
}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x9E1BC0
CIItem::CIItem()
{
    m_wTypeId = 0;
    m_strOwnerName.assign(L"", 0);
    m_pAnimation = new CCObjAnimation();
    m_pSound = NULL;
    m_pDroppedModel = NULL;
    m_dwOwnerId = 0;
    m_byDropSource = 0;
}

// 0x9E1AB0; scalar deleting dtor 0x9E1BA0.
CIItem::~CIItem()
{
    if (m_pDroppedModel)
        delete m_pDroppedModel;
    if (m_pSound)
        GetResourceMgr()->DestroySoundInterface(m_pSound);
    // m_strOwnerName, then ~CIGIDObject (0x9C2460).
}

// 0x9E1C90
CIItem* CIItem::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIItem));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIItem();
}

// 0x9E1370
void CIItem::DestroyObject(CIItem* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CIItem();
        MemCacheFree(pObject);
    }
}

// 0x9E1B80 (slot 0)
void* CIItem::GetClassMetadataAddress()
{
    return &g_CIItemRuntimeClass;
}

// 0x9E1B90 (slot 1)
int CIItem::GetClassMetadataValue()
{
    return (int)g_CIItemRuntimeClass.pParent;
}

// --- slots ---------------------------------------------------------------------------------------------

// 0x9E1720 (slot 5)
void CIItem::OnTimer(DWORD dwTimerId)
{
    switch (dwTimerId)
    {
    case TIMER_SHOW_DROPPED_MODEL:
    {
        // The dropped model takes over the drop model's place.
        float afPos[3];
        ICompoundObj* pOld = m_pAnimation->m_pAnim;
        m_pDroppedModel->m_pAnim->SetPosition(pOld->GetPosition(afPos));   // slots 10 / 20
        if (m_pAnimation)
            delete m_pAnimation;
        m_pAnimation = m_pDroppedModel;
        m_pDroppedModel = NULL;
        KillTimer(TIMER_SHOW_DROPPED_MODEL);
        break;
    }
    case TIMER_DISAPPEAR:
        StartDisappearance();
        KillTimer(TIMER_DISAPPEAR);
        break;
    case TIMER_DROP_SOUND:
        if (m_pDropSoundName)
            PlaySoundAtItem(m_pDropSoundName, m_vWorldPos, kDropSoundVolume);
        KillTimer(TIMER_DROP_SOUND);
        break;
    case TIMER_FIREWORK_SHOT:
        // ICompoundObj slot 23 takes the mod-set name as its first word.
        m_pAnimation->m_pAnim->ForwardAnimationRange(reinterpret_cast<int>(&s_strFireworkSpray), 1);
        m_bounds.max.y = (float)(m_bounds.max.y + kFireworkRise);
        PlaySoundAtItem(&s_strSmallFireworkShot, m_vWorldPos, kFireworkSoundVolume);
        if (++m_nFireworkShots > kFireworkShotCount)
            KillTimer(TIMER_FIREWORK_SHOT);
        AddTimer(TIMER_FIREWORK_EXPLOSION, kFireworkExplosionMs);
        break;
    case TIMER_FIREWORK_EXPLOSION:
        KillTimer(TIMER_FIREWORK_EXPLOSION);
        PlaySoundAtItem(&s_strSmallFireworkExplosion, m_vWorldPos, kFireworkSoundVolume);
        if (m_nFireworkShots > kFireworkShotCount)
            AddTimer(TIMER_DISAPPEAR, kFireworkDisappearMs);
        break;
    default:
        break;
    }
}

// 0x9E13C0 (slot 9)
void CIItem::Update()
{
    if (m_dwPickerGID)
    {
        CIGIDObject* pPicker = CIGIDObject::GetGidObject(m_dwPickerGID);
        if (pPicker && pPicker->IsDerivedKindOf(&g_CICharactorRuntimeClass)
            && (static_cast<CICharactor*>(pPicker)->m_wActiveStates & 1))
            return;
        m_dwPickerGID = 0;
    }
    if (m_pSound)
        m_pSound->Update3D(0, m_vWorldPos);   // slot 2: move the sound to the item
    CIObject::Update();
}

// 0x9E15B0 (slot 10)
void CIItem::Render()
{
    if (m_dwPickerGID)
        return;
    CIObject::Render();
    if (!m_bVisible)
        return;
    if (!m_dwDisplayFlags && !(m_fDistanceToPlayer < kNameLabelDistance && g_bShowItemNames))
        return;

    D3DXVECTOR3 vLabel = m_vWorldPos;
    vLabel.y = (float)(vLabel.y + kNameLabelHeight);
    D3DXVECTOR3 vScreen;
    g_pCamera->ProjectVertices(false, &vScreen, NULL, &vLabel, 1);   // video slot 33
    CGFontTexture_RenderBackground(m_abNameFont, &vScreen, kNameLabelAlpha);
}

// 0x9E21C0 (slot 19)
void CIItem::Despawn(int bImmediate)
{
    OnTransformChanged(TRANSFORM_REMOVED, 0);
    UnregisterGid();
    if (!bImmediate && m_pAnimation && m_pAnimation->m_pAnim)
    {
        // BUG(CL-1021): the decoration is NULL while the entity manager is locked.
        CIEntity* pDisappear = CEntityManager_CreateEntity(g_pEntityManager, &g_CIDecoDisappearRuntimeClass, NULL);
        SetFadeFromFull(pDisappear, m_dwEntityId, kDespawnFadeSeconds);
        return;
    }
    if (FindMappedValueById(g_pEntityManager, m_dwEntityId))
        CEntityManager_DeferEntityRemoval(g_pEntityManager, this);
}

// 0x9E1460 (slot 24)
void CIItem::LoadReferenceModel(int /*nFlags*/)
{
    const LString* pModel = &m_pRefObj->strAssocFileDrop;
    if (!m_bSpawnedNew)
    {
        m_wTypeId = m_pRefObj->wTypeBits;
        if (IsGold(m_pRefObj))
        {
            // A gold pile first plays the record's drop model; the pile model follows on the
            // drop animation's end (OnAnimationEvent).
            m_pDroppedModel = new CCObjAnimation();
            m_pDroppedModel->LoadAnimationByName(const_cast<LString*>(pModel), 1);
            m_pDroppedModel->PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);   // slot 3
            pModel = &s_strGoldPileModel;
        }
        g_pSoundManager->vfptr->PlayItemSound(g_pSoundManager, s_szDropSound, m_wTypeId, this);
    }
    LoadModelWithFallback(const_cast<LString*>(pModel), 1);
    m_pAnimation->PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);              // slot 3
}

// 0x9E1D00 (slot 25)
void CIItem::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    const SObjectDefinition* pRec = g_GlobalDataManager.FindObjectRecordById(m_dwRefObjId);
    if (pRec->IsEquipment())
    {
        BYTE byUnused;                         // equipment: one byte, read and dropped
        pMsg->ReadBytes(&byUnused, 1);
    }
    LString strOwnerName;
    if (HasOwnerName(pRec))
        MsgStream_ReadStringW16(pMsg, &strOwnerName);
    m_strOwnerName.assign(MultiToLWString(strOwnerName), 0, LWString::npos);
    if (IsGold(pRec))
        pMsg->ReadBytes(&m_dwGoldAmount, 4);

    ReadSpawnPosition(pMsg);                   // virtual (slot 23)
    pMsg->ReadBytes(&m_bHasOwner, 1);
    if (m_bHasOwner)
    {
        pMsg->ReadBytes(&m_dwOwnerId, 4);
        if (g_pLocalPlayer->GetAccountId() == m_dwOwnerId)
            m_bHasOwner = 0;
    }
    pMsg->ReadBytes(&m_byDropSource, 1);

    // The spawn position, resolved on the navigation mesh (the original passes the object's own
    // +0x74 cell / region / position block as the NavPlace).
    m_wRegionId = m_wSpawnRegionId;
    m_vLocalPos = m_vSpawnPos;
    NavPlace place;
    place.dw00      = m_dwUnknown74;
    place.dw04      = m_dwUnknown78;
    place.wRegionID = m_wRegionId;
    place.w0A       = m_wPad7E;
    place.x         = m_vLocalPos.x;
    place.y         = m_vLocalPos.y;
    place.z         = m_vLocalPos.z;
    // The client's region manager (0x0111A02C) is the shared NavMesh_new one (slot 11).
    g_pRegionManager->ResolveCell(&place, NULL);
    m_dwUnknown74 = place.dw00;
    m_dwUnknown78 = place.dw04;
    m_wRegionId   = place.wRegionID;
    m_wPad7E      = place.w0A;
    m_vLocalPos.x = place.x;
    m_vLocalPos.y = place.y;
    m_vLocalPos.z = place.z;
    m_vSpawnPos = m_vLocalPos;

    LoadReferenceModel(1);                     // virtual (slot 24)
    ApplySpawnPosition();                      // virtual (slot 27)

    if (m_strName.empty())
    {
        if (IsGold(pRec))
        {
            wchar_t szName[kNameBufferChars];
            swprintf_s(szName, kNameBufferChars, L"%d %s", m_dwGoldAmount,
                       TextTable_GetText(&g_nameTextTable, s_szGoldText)->c_str());
            m_strName.assign(szName, wcslen(szName));
        }
        else
        {
            const wchar_t* pszName = GetTextByAnsiKey(&g_nameTextTable, &pRec->strNameStrID)->c_str();
            m_strName.assign(pszName, wcslen(pszName));
            if (!m_strOwnerName.empty())
            {
                wchar_t szOwner[kOwnerBufferChars];
                swprintf_s(szOwner, kOwnerBufferChars, pRec->IsTypeId_3_3_8() ? L"(*%s)" : L"(%s)",
                           m_strOwnerName.c_str());
                m_strName.append(szOwner, wcslen(szOwner));
            }
        }
    }
    if (!m_strName.empty())
    {
        if ((!m_bHasOwner || g_pLocalPlayer->GetAccountId() != m_dwOwnerId) && m_byDropSource == kDropSourceColored)
            CGFontTexture_SetAllColorSlots(m_abNameFont, kOtherOwnerNameColor);
        CGFontTexture_SetTextWithDefaultFont(m_abNameFont, &m_strName);
    }

    SDropSpawnPos spawnPos;
    spawnPos.reserved00 = m_dwUnknown74;
    spawnPos.reserved04 = m_dwUnknown78;
    spawnPos.wRegionID  = m_wRegionId;
    spawnPos.reserved0A = m_wPad7E;
    spawnPos.fPosX      = m_vLocalPos.x;
    spawnPos.fPosY      = m_vLocalPos.y;
    spawnPos.fPosZ      = m_vLocalPos.z;
    g_DropItemManager.AddItem(m_dwGID, (int)pRec->dwDecayTime, &spawnPos, pRec->wTypeBits, m_dwOwnerId);
}

// 0x9E1A30 (slot 26)
void CIItem::ReadSpawnType(CMsgStreamBuffer* pMsg)
{
    pMsg->ReadBytes(&m_bySpawnType, 1);
    if (m_bySpawnType == SPAWN_PICKED_UP)
    {
        pMsg->ReadBytes(&m_dwPickerGID, 4);
        g_DropItemManager.ClearItemFlags(m_dwGID, 6);
    }
    else if (m_bySpawnType == SPAWN_RELEASED)
    {
        pMsg->ReadBytes(&m_dwPickerGID, 4);
        m_dwPickerGID = 0;
        g_DropItemManager.ClearItemFlags(m_dwGID, 7);
    }
}

// 0x9E1430 (slot 33)
float CIItem::IntersectRay(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pDir)
{
    return (float)m_pAnimation->ComputeAnimationMetric(const_cast<float*>(static_cast<const float*>(*pOrigin)),
                                                       const_cast<float*>(static_cast<const float*>(*pDir)));
}

// 0x9E1390 (CAnimationCallback slot 0)
int CIItem::OnAnimationEvent(int nKind, int /*nParam*/, int /*nExtra*/)
{
    if (nKind == kAnimEventDropEnded && m_pDroppedModel)
        AddTimer(TIMER_SHOW_DROPPED_MODEL, kShowModelDelayMs);
    return 0;
}

// --- members ---------------------------------------------------------------------------------------

// 0x9E1670
void CIItem::StartDisappearance()
{
    CIEntity* pDisappear = CEntityManager_CreateEntity(g_pEntityManager, &g_CIDecoDisappearRuntimeClass, NULL);
    if (pDisappear)
        SetFadeFromFull(pDisappear, m_dwEntityId, kDisappearFadeSeconds);
}
