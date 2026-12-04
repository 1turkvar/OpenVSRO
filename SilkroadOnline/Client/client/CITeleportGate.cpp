#include "CITeleportGate.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s
#include <wchar.h>                              // wcslen
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "StringConvert.h"                      // WideToLString
#include "CCObjAnimation.h"                     // the model
#include "CICPlayer.h"                          // g_pLocalPlayer (owner name test)
#include "Data/CTeleportBuilding.h"             // STeleportBuildingRecord
#include "Data/RefShopLookups.h"                // g_GlobalDataManager, SItemDataView
#include "SCharDependentDataView.h"             // g_charDependentDataView (the local party)

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// The runtime-class record and class id of CITeleportGate (data of the class registration).
// 0x00EF1DAC (registered at 0xD768B0): "CITeleportGate", sizeof 0x364, base CIRuntimeStruct.
SGWndRuntimeClass g_CITeleportGateRuntimeClass("CITeleportGate", CITeleportGate::CreateObject, CITeleportGate::DestroyObject,
                                               &g_CIRuntimeStructRuntimeClass, sizeof(CITeleportGate), 0);
// The text table (unported).
extern char  g_nameTextTable;             // 0x00EEDE90

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------
// The text of a text-table key (free; receiver = the table).
extern const LWString* (__thiscall* TextTable_GetText)(void* pTable, const wchar_t* pszKey);    // 0x8C9C30
// CCharacterDependentData::FindPartyPlayerById (unported): the name of the party member dwId.
extern const LWString* (__thiscall* CCharacterDependentData_FindPartyPlayerById)(SCharDependentDataView* pData,
                                                                               DWORD dwId);    // 0x9921E0
// The ray / bounding-box test (free; pDir is also passed in ECX by the original).
extern double (__cdecl* RayBoundingBoxDistance)(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pDir,
                                                const SCompoundBounds* pBounds, void* pTransform);  // 0xA5B000

namespace
{
    const float kEmptyBoundsExtent = 1.0e38f;   // flt_E1B85C / flt_E1B858 (+/-)

    // Tooltip text keys (off_DE4778 / off_DE473C and the inline literals of ReadSpawnData).
    const wchar_t s_szGateTitle[]       = L"UIIT_STT_GOD_TELTOPRT_GATE_1";
    const wchar_t s_szGateFooter[]      = L"UIIT_STT_GOD_TELTOPRT_GATE_2";
    const wchar_t s_szPartyMaster[]     = L"UIIT_STT_GOD_PARTY_MASTER";
    const wchar_t s_szLevelExtent[]     = L"UIIT_STT_GOD_LV_EXTENT";
    const wchar_t s_szItemClass[]       = L"UIIT_STT_GOD_CLASS";
    const wchar_t s_szItemClass1[]      = L"UIIT_STT_GOD_CLASS_1";
    const wchar_t s_szItemClass2[]      = L"UIIT_STT_GOD_CLASS_2";
    const wchar_t s_szItemClass3[]      = L"UIIT_STT_GOD_CLASS_3";
    const wchar_t s_szItemClass4[]      = L"UIIT_STT_GOD_CLASS_4";
    const wchar_t s_szLevelRangeFormat[] = L"%d - %d";    // aD_38

    const int kNameBufferChars  = 64;
    const int kLineBufferChars  = 256;
    const int kShortBufferChars = 32;
}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x9EA6B0
CITeleportGate::CITeleportGate()
{
    m_pickBounds.min.x = kEmptyBoundsExtent;
    m_pickBounds.min.y = kEmptyBoundsExtent;
    m_pickBounds.min.z = kEmptyBoundsExtent;
    m_pickBounds.max.x = -kEmptyBoundsExtent;
    m_pickBounds.max.y = -kEmptyBoundsExtent;
    m_pickBounds.max.z = -kEmptyBoundsExtent;
    D3DXMatrixIdentity(&m_matWorld);
    // m_texts and m_entries start empty (member constructors).
}

// 0x9EA610; scalar deleting dtor 0x9EA7F0.
CITeleportGate::~CITeleportGate()
{
    // m_entries (element range 0x9E9E60), m_texts (0x9E9CF0), then ~CIRuntimeStruct (0x56DEC0).
}

// 0x9EA810
CITeleportGate* CITeleportGate::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CITeleportGate));
    if (!pBlock)
        return NULL;
    return new (pBlock) CITeleportGate();
}

// 0x9E9AD0
void CITeleportGate::DestroyObject(CITeleportGate* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CITeleportGate();
        MemCacheFree(pObject);
    }
}

// 0x9EA690 (slot 0)
void* CITeleportGate::GetClassMetadataAddress()
{
    return &g_CITeleportGateRuntimeClass;
}

// 0x9EA6A0 (slot 1)
int CITeleportGate::GetClassMetadataValue()
{
    return (int)g_CITeleportGateRuntimeClass.pParent;
}

// --- slots ---------------------------------------------------------------------------------------------

// 0x9E9EB0 (slot 25)
void CITeleportGate::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    CIRuntimeStruct::ReadSpawnData(pMsg);

    if (m_bHasOwner == 1)
    {
        if (m_byOwnerKind == OWNER_PARTY_MASTER)
        {
            // Only the local party's gate is set up.
            if (m_dwOwnerId != g_charDependentDataView.dwPartyId)
                return;
            const LWString* pMaster = CCharacterDependentData_FindPartyPlayerById(&g_charDependentDataView,
                                                                                 g_charDependentDataView.dwPartyMasterId);
            wchar_t szLine[kNameBufferChars];
            swprintf_s(szLine, kNameBufferChars, TextTable_GetText(&g_nameTextTable, s_szPartyMaster)->c_str(),
                       pMaster->c_str());
            m_texts.strPartyMaster.assign(szLine, wcslen(szLine));
        }
        else if (m_byOwnerKind == OWNER_NAMED)
        {
            // Only the local character's gate is set up.
            if (m_strOwnerName != WideToLString(g_pLocalPlayer->GetCharName()))
                return;
        }
    }

    if (m_dwRequiredItemId)
    {
        SItemDataView* pItem = g_GlobalDataManager.GetItemData(m_dwRequiredItemId);
        if (pItem)
        {
            wchar_t szValue[kShortBufferChars];
            wchar_t szLine[kLineBufferChars];
            swprintf_s(szValue, kShortBufferChars, s_szLevelRangeFormat, pItem->dwLevelRangeLow, pItem->dwLevelRangeHigh);
            swprintf_s(szLine, kLineBufferChars, TextTable_GetText(&g_nameTextTable, s_szLevelExtent)->c_str(), szValue);
            m_texts.strLevelRange.assign(szLine, wcslen(szLine));

            const wchar_t* pszClassKey = NULL;
            switch (pItem->dwItemClass)
            {
            case 1: pszClassKey = s_szItemClass1; break;
            case 2: pszClassKey = s_szItemClass2; break;
            case 3: pszClassKey = s_szItemClass3; break;
            case 4: pszClassKey = s_szItemClass4; break;
            default: break;   // BUG(CL-1031): szValue keeps the level range text
            }
            if (pszClassKey)
                swprintf_s(szValue, kShortBufferChars, L"%s", TextTable_GetText(&g_nameTextTable, pszClassKey)->c_str());
            swprintf_s(szLine, kLineBufferChars, TextTable_GetText(&g_nameTextTable, s_szItemClass)->c_str(), szValue);
            m_texts.strItemClass.assign(szLine, wcslen(szLine));
        }
    }

    // The pick box: the building's BC radius around the position, its BC height up and down.
    STeleportBuildingRecord* pBuilding = g_GlobalDataManager.GetTeleportBuildingRecord(m_dwRefObjId);
    m_fBCRadius = (float)(int)pBuilding->dwBCRadius;
    m_fBCHeight = (float)(int)pBuilding->dwBCHeight;
    m_pickBounds.min.x = -m_fBCRadius;
    m_pickBounds.min.y = -m_fBCHeight;
    m_pickBounds.min.z = -m_fBCRadius;
    m_pickBounds.max.x = m_fBCRadius;
    m_pickBounds.max.y = m_fBCHeight;
    m_pickBounds.max.z = m_fBCRadius;

    m_wRegionId = m_wSpawnRegionId;
    m_vLocalPos = m_vSpawnPos;

    if (!pBuilding->strModelFile.empty())
    {
        m_pAnimation = new CCObjAnimation();
        m_pAnimation->LoadAnimationByName(&pBuilding->strModelFile, 1);
        m_pAnimation->PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);   // slot 3
    }
    UpdateWorldPosition(1);
    D3DXMatrixIdentity(&m_matWorld);
}

// 0x9E9B60 (slot 33)
float CITeleportGate::IntersectRay(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pDir)
{
    m_matWorld._41 = m_vWorldPos.x;
    m_matWorld._42 = m_vWorldPos.y;
    m_matWorld._43 = m_vWorldPos.z;
    return (float)RayBoundingBoxDistance(pOrigin, pDir, &m_pickBounds, &m_matWorld);
}

// --- tooltip -------------------------------------------------------------------------------------------

// 0x9EA880
void CITeleportGate::BuildTooltip(LVector<LWString>::Type* pLines)
{
    LWString strBlank;
    strBlank.assign(L"", 0);
    LWString strTitle(*TextTable_GetText(&g_nameTextTable, s_szGateTitle), 0, LWString::npos);
    LWString strFooter(*TextTable_GetText(&g_nameTextTable, s_szGateFooter), 0, LWString::npos);

    pLines->push_back(strTitle);
    pLines->push_back(strBlank);
    if (!m_texts.strPartyMaster.empty())
        pLines->push_back(m_texts.strPartyMaster);
    if (!m_texts.strUnknown1C.empty())
        pLines->push_back(m_texts.strUnknown1C);
    if (!m_texts.strLevelRange.empty())
        pLines->push_back(m_texts.strLevelRange);
    if (!m_texts.strItemClass.empty())
        pLines->push_back(m_texts.strItemClass);
    pLines->push_back(strBlank);
    pLines->push_back(strFooter);
}
