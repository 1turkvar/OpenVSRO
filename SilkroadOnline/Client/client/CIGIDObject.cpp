#include "CIGIDObject.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer::ReadBytes
#include "StringConvert.h"                      // WideToLString
#include "TypeID.h"                             // STypeID
#include "Data/SObjectDefinition.h"             // m_pRefObj / m_pOrgRefObj
#include "Data/RefShopLookups.h"                // g_GlobalDataManager (0x93F710 / 0x93F670)
#include "SWorldView.h"                         // g_worldView (SetOriginRegion)
#include "CICharactor.h"                        // the character part of ChangeReferenceObject / SetTitle
#include "CICMonster.h"                          // CICMonster substitution flag (Despawn)
#include "SGInterfaceView.h"

// --- the GID maps (IGIDObject.cpp statics) -----------------------------------------------------------
LMap<DWORD, CIGIDObject*>::Type g_sHashGID;           // 0x00EEF5F8
LHashMap<LWString, DWORD>::Type g_sHashGIDByName;     // 0x00EEF604

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// 0x00EEF62C (registered at 0xD76310): "CIGIDObject", sizeof 0x254, base CIObject.
SGWndRuntimeClass g_CIGIDObjectRuntimeClass("CIGIDObject", CIGIDObject::CreateObject, CIGIDObject::DestroyObject,
                                            &g_CIObjectRuntimeClass, sizeof(CIGIDObject), 0);
// Runtime-class records (each class's slot 0 returns its record): the IsKindOf tests and the classes
// CreateIGIDObjectByType creates.
extern SGWndRuntimeClass g_CICharactorRuntimeClass;   // 0x00EF1A5C  CICharactor
extern SGWndRuntimeClass g_CICMonsterRuntimeClass;   // 0x00EF1A84  CICMonster       (slot 0 0x9D3320)
extern SGWndRuntimeClass g_CICMonsterNPCRuntimeClass;   // 0x00EE77AC  CICMonsterNPC    (slot 0 0x534B60)
extern SGWndRuntimeClass g_CICUserRuntimeClass;   // 0x00EF1BC0  CICUser          (slot 0 0x9DC100)
extern SGWndRuntimeClass g_CIItemRuntimeClass;   // 0x00EF1C28  CIItem           (slot 0 0x9E1B80)
extern SGWndRuntimeClass g_CICNPCRuntimeClass;   // 0x00EF1AC4  CICNPC           (slot 0 0x9D4450)
extern SGWndRuntimeClass g_CITeleportGateRuntimeClass;   // 0x00EF1DAC  CITeleportGate   (slot 0 0x9EA690)
extern SGWndRuntimeClass g_CICCosRuntimeClass;   // 0x00EEF6F0  CICCos           (slot 0 0x9C5E60)
extern SGWndRuntimeClass g_CICGuardRuntimeClass;   // 0x00EEF710  CICGuard         (slot 0 0x9C6F80)
extern SGWndRuntimeClass g_CICATStructRuntimeClass;   // 0x00EE774C  CICATStruct      (slot 0 0x52EA60)
extern SGWndRuntimeClass g_CIEventRuntimeObjRuntimeClass;   // 0x00EE77D8 CIEventRuntimeObj (slot 0 0x535530)
extern SGWndRuntimeClass g_CIDecoDisappearRuntimeClass;   // 0x0110A790  CIDecoDisappear  (slot 0 0xA49950)
// The CGInterface singleton pointer (same view as CIObject::Render's).
extern SGInterfaceView* g_pCGInterface;  // 0x0110F80C

// The entity manager (unported: CreateEntity 0xBA36D0, DeferEntityRemoval 0xBA3770) and its single
// instance pointer.
class CEntityManager;
extern CEntityManager* g_pEntityManager; // 0x0110F7D8

// The global-id hash map behind 0xA95D30 (instance 0x0110AF80, unported); it returns the model record
// (SCharLodData) whose dwExtraRefData ChangeReferenceObject copies into the character.
struct SGlobalIdHashMapView;
extern SGlobalIdHashMapView g_globalIdHashMap;   // 0x0110AF80

// --- foreign functions (thiscall members modelled as typed pointers; VC8 forbids __thiscall on a free
// function, so the first parameter is the ECX receiver) -----------------------------------------------
// CEntityManager members: create an entity of a runtime class (NULL while the manager is locked),
// look an entity up by id, queue an entity for removal.
extern CIEntity* (__thiscall* CEntityManager_CreateEntity)(CEntityManager* pManager, const void* pRuntimeClass,
                                                           void* pCreateParam);                 // 0xBA36D0
extern void (__thiscall* CEntityManager_DeferEntityRemoval)(CEntityManager* pManager, CIEntity* pEntity); // 0xBA3770
extern CIEntity* (__thiscall* FindMappedValueById)(CEntityManager* pManager, DWORD dwEntityId);  // 0x517250
// CIDecoDisappear (owner of the record 0x110A790): start fading the entity dwTargetEntityId out over
// fSeconds (alpha 255, rate 255 / fSeconds).
extern void (__thiscall* SetFadeFromFull)(CIEntity* pDisappear, DWORD dwTargetEntityId, float fSeconds); // 0xA49970
// CICharactor members (unported).
// The global-id lookup (free in the index): the record of dwId, retried with dwFallback / a default.
extern SCharLodData* (__thiscall* FindInGlobalIdHashMap)(SGlobalIdHashMapView* pMap, DWORD dwId,
                                                         const SObjectDefinition* pFallback);   // 0xA95D30
// CGInterface::SetSelectedTarget (unported).
extern void (__thiscall* CGInterface_SetSelectedTarget)(SGInterfaceView* pInterface, DWORD dwGID); // 0x778650
// The embedded CGFontTexture (unported; same externs as CTextBoard's).
extern void (__thiscall* CGFontTexture_Construct)(void* font);                                  // 0x8B4F30
extern void (__thiscall* CGFontTexture_Destruct)(void* font);                                   // 0x8B3CD0
extern void (__thiscall* CGFontTexture_SetAllColorSlots)(void* font, DWORD dwColor);            // 0x8B2B70
extern void (__thiscall* CGFontTexture_SetTextWithDefaultFont)(void* font, const LWString* pText); // 0x8B3BD0
extern void (__thiscall* CGFontTexture_SetMaskSlot)(void* font, int nSlot, DWORD dwMask);       // 0x8B4400

namespace
{
    // Source file of the four assertions (lines 96, 115, 267, 282).
    const char s_szGIDObjectFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\IGIDObject.cpp";

    const float  kInitialDistance    = 1000.0f;              // flt_DA95EC
    const float  kDespawnFadeSeconds = 1.5f;                 // flt_D819EC
    const int    kScalePercentOne    = 100;                  // ref record scale 100 = 1.0
    const double kScalePercentUnit   = 100.0;                // dbl_E1B7D8
    const double kHeadingUnits       = 65535.0;              // dbl_DDE7B0: full turn of the 16-bit heading
    const double kDegreesPerTurn     = 360.0;                // dbl_DDE7A8
    const double kRadiansPerDegree   = 0.01745329238474369;  // dbl_E1B8D8: (float)(PI/180) as a double
    const double kHalfPi             = 1.5707963705062866;   // (float)(PI/2) as a double
    const double kTwoPi              = 6.2831854820251465;   // (float)(2*PI) as a double
    const WORD   kAllStateBits       = 0xFFFF;               // CICharactor state-bit mask (16 states)
    const BYTE   kKindWithTitle      = 4;                    // CICharactor kind that keeps its title
    const DWORD  kTitleColor         = 0xFFFFE65B;           // -6565
    const int    kFontMaskAllSlots   = 5;                    // CGFontTexture::SetMaskSlot: every slot
    const DWORD  kTitleFontMask      = 3;

    // The original downcasts an object that passed IsKindOf(CICharactor).
    CICharactor* AsCharactor(CIGIDObject* pObject)
    {
        return static_cast<CICharactor*>(pObject);
    }

    // The 14-byte position block of the spawn packet.
    struct SSpawnPositionBlock
    {
        D3DXVECTOR3 vPos;       // +0x00
        WORD        wHeading;   // +0x0C  0..65535 = one turn
        WORD        wPad;       // +0x0E  not read
    };
    C_ASSERT(offsetof(SSpawnPositionBlock, wHeading) == 0x0C);
    const int kSpawnPositionBlockSize = 0x0E;
}

// 0x9C2340
CIGIDObject::CIGIDObject()
{
    // CIObject base ctor (0x9C4860), both CIGIDObject vptrs (0xDE1D2C / 0xDE1D1C), the
    // CClassLink<CIGIDObject> member ctor (0x9C1E30), then the two string/font pairs.
    CGFontTexture_Construct(m_abNameFont);
    CGFontTexture_Construct(m_abTitleFont);

    m_fDistanceToPlayer = kInitialDistance;
    m_dwGID             = 0;
    m_pRefObj           = NULL;
    m_fModelHeight      = 0.0f;
    m_pOrgRefObj        = NULL;
    m_dwDisplayFlags    = 0;
    m_dwRefObjId        = 0;
    m_bySpawnType       = 0;
    m_bSpawnedNew       = 0;
    m_dwState           = 0;   // CIEntity +0x40 (1 after CIEntity's ctor)
}

// 0x9C2460
CIGIDObject::~CIGIDObject()
{
    if (g_pCGInterface && m_dwGID == g_pCGInterface->dwSelectedObjectId)   // 0x778B70 inlined
        CGInterface_SetSelectedTarget(g_pCGInterface, 0);

    CGFontTexture_Destruct(m_abTitleFont);
    CGFontTexture_Destruct(m_abNameFont);
    // m_strTitle, m_strName, m_gidLink (vptr 0xDE1CE4 + Unlink 0x9C19D0) and ~CIObject (0x9C4980) follow.
}

// 0x9C2620
CIGIDObject* CIGIDObject::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIGIDObject));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIGIDObject();
}

// 0x9C1810
void CIGIDObject::DestroyObject(CIGIDObject* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CIGIDObject();
        MemCacheFree(pObject);
    }
}

// 0x9C2430 (slot 0)
void* CIGIDObject::GetClassMetadataAddress()
{
    return &g_CIGIDObjectRuntimeClass;
}

// 0x9C2450 (slot 1)
int CIGIDObject::GetClassMetadataValue()
{
    return (int)g_CIGIDObjectRuntimeClass.pParent;
}

// 0x535520 (slot 33)
float CIGIDObject::IntersectRay(const D3DXVECTOR3* /*pOrigin*/, const D3DXVECTOR3* /*pDir*/)
{
    return -1.0f;
}

// ---- GID registration -------------------------------------------------------------------------------

// 0x9C3790
void CIGIDObject::RegisterGid(DWORD dwGID)
{
    if (g_sHashGID.find(dwGID) != g_sHashGID.end())
        if (!BSAssertDialog(267, s_szGIDObjectFile, "it == g_sHashGID.end() : %d", dwGID))
            __debugbreak();

    m_dwGID = dwGID;
    g_sHashGID[m_dwGID] = this;
}

// 0x9C3270
void CIGIDObject::UnregisterGid()
{
    LMap<DWORD, CIGIDObject*>::Type::iterator it = g_sHashGID.find(m_dwGID);
    if (it == g_sHashGID.end())
        if (!BSAssertDialog(282, s_szGIDObjectFile, "it != g_sHashGID.end()"))
            __debugbreak();
    // BUG(CL-1012): a continued assertion erases end().
    g_sHashGID.erase(it);
    m_dwGID = 0;
}

// 0x9C3830 (slot 18)
void CIGIDObject::ChangeGID(DWORD dwNewGID)
{
    UnregisterGid();
    RegisterGid(dwNewGID);
}

// 0x9C3220
CIGIDObject* CIGIDObject::GetGidObject(DWORD dwGID)
{
    LMap<DWORD, CIGIDObject*>::Type::iterator it = g_sHashGID.find(dwGID);
    if (it == g_sHashGID.end())
        return NULL;
    return it->second;
}

// 0x9C31A0
CIGIDObject* CIGIDObject::GetGidObjectChecked(DWORD dwGID, const char* pszFile, int nLine)
{
    LMap<DWORD, CIGIDObject*>::Type::iterator it = g_sHashGID.find(dwGID);
    if (it == g_sHashGID.end())
        if (!BSAssertDialog(115, s_szGIDObjectFile, "it != g_sGID.end() %s(%d) - %d", pszFile, nLine, dwGID))
            __debugbreak();
    // BUG(CL-1012): a continued assertion dereferences end().
    return it->second;
}

// 0x9C2C20
void CIGIDObject::ReleaseAllGidObjects()
{
    // Despawn unregisters the object, so the map shrinks by one per call.
    while (!g_sHashGID.empty())
        g_sHashGID.begin()->second->Despawn(1);
}

// ---- name map ---------------------------------------------------------------------------------------

// 0x9C3A00
int CIGIDObject::RegisterNameMapping(const LWString& strName)
{
    if (g_sHashGIDByName.find(strName) != g_sHashGIDByName.end())
        return 0;
    g_sHashGIDByName[strName] = m_dwGID;
    return 1;
}

// 0x9C35E0
CIGIDObject* CIGIDObject::GetGidObjectByName(const LWString& strName)
{
    LHashMap<LWString, DWORD>::Type::iterator it = g_sHashGIDByName.find(strName);
    if (it == g_sHashGIDByName.end())
        return NULL;
    return GetGidObject(it->second);
}

// 0x9C3640
DWORD CIGIDObject::GetGidByName(const LWString& strName)
{
    LHashMap<LWString, DWORD>::Type::iterator it = g_sHashGIDByName.find(strName);
    if (it == g_sHashGIDByName.end())
        return 0;
    return it->second;
}

// 0x9C3580 (`retn 4` without using ECX in the original)
int CIGIDObject::RemoveNameMapping(const LWString& strName)
{
    LHashMap<LWString, DWORD>::Type::iterator it = g_sHashGIDByName.find(strName);
    if (it == g_sHashGIDByName.end())
        return 0;
    g_sHashGIDByName.erase(it);
    return 1;
}

// ---- spawn factory ----------------------------------------------------------------------------------

// 0x9C1CE0
CIGIDObject* CIGIDObject::CreateGidObjectOfClass(const void* pRuntimeClass, DWORD dwRefObjId)
{
    // No null check of the created entity (exact).
    CIGIDObject* pObject = static_cast<CIGIDObject*>(
        CEntityManager_CreateEntity(g_pEntityManager, pRuntimeClass, NULL));
    pObject->SetReferenceObjectId(dwRefObjId);
    return pObject;
}

// 0x9C1FA0
CIGIDObject* CIGIDObject::CreateIGIDObjectByType(DWORD dwRefObjId)
{
    STypeID tid = g_GlobalDataManager.GetTIDFromObjectID(dwRefObjId);

    if (tid.Bionic())
    {
        if (tid.GetTID1() == 1 && tid.GetTID2() == 2 && tid.GetTID3() == 1 && tid.GetTID4() == 5)
            return CreateGidObjectOfClass(&g_CICMonsterNPCRuntimeClass, dwRefObjId);
        if (tid.GetTID1() == 1 && tid.GetTID2() == 2 && tid.GetTID3() == 1)
            return CreateGidObjectOfClass(&g_CICMonsterRuntimeClass, dwRefObjId);
        if (tid.GetTID1() == 1 && tid.GetTID2() == 1)
            return CreateGidObjectOfClass(&g_CICUserRuntimeClass, dwRefObjId);
    }
    else if (tid.GetTID1() == 3)
    {
        return CreateGidObjectOfClass(&g_CIItemRuntimeClass, dwRefObjId);
    }

    if (tid.IsTypeId_Flag1_1_2_2())
        return CreateGidObjectOfClass(&g_CICNPCRuntimeClass, dwRefObjId);
    if (tid.IsTypeId_4_1())
        return CreateGidObjectOfClass(&g_CITeleportGateRuntimeClass, dwRefObjId);
    if (tid.IsTypeId_1_2_3())
        return CreateGidObjectOfClass(&g_CICCosRuntimeClass, dwRefObjId);
    if (tid.IsTidItemEquip4())
        return CreateGidObjectOfClass(&g_CICGuardRuntimeClass, dwRefObjId);
    if (tid.IsTeleportPortal())
        return CreateGidObjectOfClass(&g_CICATStructRuntimeClass, dwRefObjId);
    if (tid.IsTypeId_4_2())
        return CreateGidObjectOfClass(&g_CIEventRuntimeObjRuntimeClass, dwRefObjId);

    if (!BSAssertDialog(96, s_szGIDObjectFile, "false"))
        __debugbreak();
    // BUG(CL-1013): the original then passes the TypeID word itself as the runtime class.
    return NULL;
}

// 0x9C40B0
float CIGIDObject::NormalizeAnglePlusHalfPi(float fAngle)
{
    // Each step is rounded to float (the original spills to its float argument slot).
    float fResult = (float)(fAngle + kHalfPi);
    while (fResult >= kTwoPi)
        fResult = (float)(fResult - kTwoPi);
    return fResult;
}

// ---- ref object -------------------------------------------------------------------------------------

// 0x9C1840
void CIGIDObject::SetReferenceObjectId(DWORD dwRefObjId)
{
    m_dwRefObjId = dwRefObjId;
    if (dwRefObjId == (DWORD)-1)
        return;

    // No null check of the record (exact).
    m_pRefObj = g_GlobalDataManager.FindObjectRecordById(dwRefObjId);
    if (m_pRefObj->dwOrgObjID)
        m_pOrgRefObj = g_GlobalDataManager.FindObjectRecordById(m_pRefObj->dwOrgObjID);
}

LString* CIGIDObject::GetReferenceModelPath() const
{
    if (m_pRefObj->strModelFile.empty() && m_pOrgRefObj)
        return &m_pOrgRefObj->strModelFile;
    return &m_pRefObj->strModelFile;
}

// 0x535510 (slot 31)
DWORD CIGIDObject::GetRefObjId()
{
    return m_dwRefObjId;
}

// 0x9C1D10 (slot 24)
void CIGIDObject::LoadReferenceModel(int nFlags)
{
    LoadModelWithFallback(GetReferenceModelPath(), nFlags);
}

// 0x9C1D40 (slot 32)
void CIGIDObject::ChangeReferenceObject(DWORD dwRefObjId)
{
    float fYaw = m_fYaw;
    if (IsKindOf(&g_CICharactorRuntimeClass))
        AsCharactor(this)->ClearStatesByMask(kAllStateBits);

    SetReferenceObjectId(dwRefObjId);
    LoadModelWithFallback(GetReferenceModelPath(), 1);   // the body of slot 24, not a virtual call

    float fScale = 1.0f;
    if ((int)m_pRefObj->dwScale != kScalePercentOne)
        fScale = (float)((int)m_pRefObj->dwScale / kScalePercentUnit);
    SetScale(fScale);
    UpdateModelHeight();                                 // slot 28
    UpdateWorldPosition(1);
    SetAngle(fYaw);

    if (IsKindOf(&g_CICharactorRuntimeClass))
    {
        CICharactor* pChar = AsCharactor(this);
        pChar->ApplyMovementState();
        // No null check of the record (exact).
        pChar->m_dwExtraRefData = FindInGlobalIdHashMap(&g_globalIdHashMap, dwRefObjId, NULL)->dwExtraRefData;
    }
}

// 0x9C1880 (slot 22)
void CIGIDObject::LoadReferenceData(CMsgStreamBuffer* /*pMsg*/)
{
}

// ---- spawn packet -----------------------------------------------------------------------------------

// 0x9C3A70 (slot 23)
void CIGIDObject::ReadSpawnPosition(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID;
    pMsg->ReadBytes(&dwGID, sizeof(dwGID));
    RegisterGid(dwGID);
    pMsg->ReadBytes(&m_wSpawnRegionId, sizeof(m_wSpawnRegionId));

    SSpawnPositionBlock block;
    pMsg->ReadBytes(&block, kSpawnPositionBlockSize);
    m_vSpawnPos = block.vPos;

    float fHeading = (float)((int)block.wHeading / kHeadingUnits * kDegreesPerTurn * kRadiansPerDegree);
    m_fSpawnAngle = fHeading;   // the raw heading, then the normalised one (exact)
    m_fSpawnAngle = NormalizeAnglePlusHalfPi(fHeading);
}

// 0x9C2440 (slot 25)
void CIGIDObject::ReadSpawnData(CMsgStreamBuffer* /*pMsg*/)
{
}

// 0x9C2180 (slot 26)
void CIGIDObject::ReadSpawnType(CMsgStreamBuffer* pMsg)
{
    pMsg->ReadBytes(&m_bySpawnType, sizeof(m_bySpawnType));
}

// 0x9C1890 (slot 27)
void CIGIDObject::ApplySpawnPosition()
{
    m_vLocalPos = m_vSpawnPos;
    m_wRegionId = m_wSpawnRegionId;
    UpdateWorldPosition(1);
    UpdateModelHeight();                                 // slot 28 (tail call)
}

// 0x9C18E0 (slot 28)
void CIGIDObject::UpdateModelHeight()
{
    ICompoundObj* pModel = GetCompoundObj();
    const SCompoundBounds* pBounds = static_cast<const SCompoundBounds*>(pModel->GetBounds());   // slot 4
    // ICompoundObj slot 8 returns the value SetScale passed to slot 9: the model scale.
    m_fModelHeight = pModel->GetAnimationSpeed() * pBounds->max.y;
}

// ---- removal ----------------------------------------------------------------------------------------

// 0x9C32F0 (slot 19)
void CIGIDObject::Despawn(int bImmediate)
{
    OnTransformChanged(TRANSFORM_REMOVED, 0);
    UnregisterGid();

    if (!bImmediate && m_pAnimation && m_pAnimation->m_pAnim)
    {
        // Leave a fading copy of the model behind; a substituted monster vanishes at once.
        CIEntity* pDisappear = CEntityManager_CreateEntity(g_pEntityManager, &g_CIDecoDisappearRuntimeClass, NULL);
        float fSeconds = kDespawnFadeSeconds;
        if (IsExactKindOf(&g_CICMonsterRuntimeClass)
            && static_cast<CICMonster*>(this)->m_dwSubstituted)
            fSeconds = 0.0f;
        // BUG(CL-1014): pDisappear is NULL while the entity manager is locked.
        SetFadeFromFull(pDisappear, m_dwEntityId, fSeconds);
        return;
    }

    if (FindMappedValueById(g_pEntityManager, m_dwEntityId))
        CEntityManager_DeferEntityRemoval(g_pEntityManager, this);
}

// 0x9C1940 (slot 20)
bool CIGIDObject::IsVisible()
{
    return m_bVisible != 0;
}

// 0x9C1950 (slot 21)
int CIGIDObject::CanDisplay()
{
    return 1;
}

// ---- name / title -----------------------------------------------------------------------------------

// 0x9C2710 (slot 29)
void CIGIDObject::SetName(const LWString* pName, int bRebuild)
{
    m_strName.assign(*pName, 0, LWString::npos);
    if (bRebuild)
        CGFontTexture_SetTextWithDefaultFont(m_abNameFont, &m_strName);
}

// 0x9C28A0 (slot 30)
void CIGIDObject::SetTitle(LWString* pTitle, int bRebuild)
{
    // Only one character kind shows a title; every other character's title is blanked (in the
    // caller's string too).
    if (IsKindOf(&g_CICharactorRuntimeClass))
    {
        if (AsCharactor(this)->GetObjectKind() != kKindWithTitle)   // CICharactor slot 43
            pTitle->clear();
    }

    m_strTitle.assign(*pTitle, 0, LWString::npos);
    CGFontTexture_SetAllColorSlots(m_abTitleFont, kTitleColor);
    if (bRebuild)
    {
        if (!m_strTitle.empty())
            m_strTitle.append(L" ", 1);
        CGFontTexture_SetTextWithDefaultFont(m_abTitleFont, &m_strTitle);
    }
    CGFontTexture_SetMaskSlot(m_abTitleFont, kFontMaskAllSlots, kTitleFontMask);
}

// 0x9C22F0
LString CIGIDObject::GetNarrowName() const
{
    return WideToLString(m_strName);
}

// 0x9C1920
void CIGIDObject::SetNameColor(DWORD dwColor)
{
    CGFontTexture_SetAllColorSlots(m_abNameFont, dwColor);
}

// 0x9C1930
void CIGIDObject::SetTitleColor(DWORD dwColor)
{
    CGFontTexture_SetAllColorSlots(m_abTitleFont, dwColor);
}

// 0x9C2690 (slot 2): scalar deleting destructor. Compiler-emitted from the virtual ~CIGIDObject; it
// calls ~CIGIDObject, frees this via MemCacheFree (0xB96130) when flags bit 0 is set, returns this.

extern SWorldView g_worldView;          // 0x01101950 (accessor 0x9EDD60 inlined)
extern WORD       g_wOriginRegionId;    // 0x00EEF68C the region the world coordinates start in

// 0x4FB510
void SetOriginRegion(WORD wRegionId)
{
    g_wOriginRegionId = wRegionId;
    g_worldView.vfptr->SetCurrentRegion(&g_worldView, wRegionId);
    typedef CClassLink<CIGIDObject> GidLink;
    for ( GidLink* pLink = GidLink::IterFirst(); pLink; pLink = GidLink::IterNext() )
    {
        CIGIDObject* pObject = CONTAINING_RECORD(pLink, CIGIDObject, m_gidLink);
        if ( pObject )
            pObject->UpdateWorldPosition(1);
    }
}
