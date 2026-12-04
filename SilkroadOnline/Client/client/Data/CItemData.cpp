#include "client/Data/CItemData.h"

#include <stdlib.h>                         // free, wcstol
#include <string.h>                         // memset

#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW, STRING_SEPARATORS_W
#include "client/RefDataString.h"               // SetRefDataString, REFDATA_FOLDER_*
#include "client/StringConvert.h"               // WideToLString
#include "client/CDataManagerCore.h"            // CharacterVisualChange::CDataManagerCore
#include "client/TypeID.h"                      // STypeID::IsArmor (0x56FA30)
#include "client/CICUser.h"                     // GetEquipSlotFromTypeId (0x9DB5E0)
#include "client/Data/SpecialItemSet.h"         // GetSpecialItemSet / RegisterSpecialItem
#include "client/CGlobalDataManager.h"          // g_GlobalDataManager.GetItemData (0x93F5F0)

// --- globals ---
extern char g_gameDataManager;                  // 0xEEDF08 global static-data manager
// 0xEE73C0: the character visual-change table (really the derived CDataManager; the base method is
// all this file calls).
extern CharacterVisualChange::CDataManagerCore g_charVisualChangeData;

// --- foreign (unported) record views and helpers used by Parse ---

// Equipment-set data record (foreign; set-record map at g_gameDataManager +0x6E0). Partial offset
// view -- only the two fields the item parse touches; the rest of the record is opaque.
struct SItemSetRecordView
{
    // 0x666470 (thiscall on the record): the set-item list key of an armor piece:
    // dwKeyBase << 16 | 3 * (byExt1C4 + 3 * (byCountry + 3 * (byExt1D0 + 37 * byRarity))) + the
    // armor kind (TypeID3 1..3 -> 0..2, 9..11 -> 0..2).
    DWORD PackArmorSetKey(BYTE byTID3, BYTE byCountry, BYTE byExt1C4, BYTE byExt1D0, BYTE byRarity) const
    {
        const DWORD dwKind = (byTID3 <= 3) ? (DWORD)(byTID3 - 1) : (DWORD)(byTID3 - 9);
        const DWORD dwGroup = byExt1C4 + 3 * (byCountry + 3 * (byExt1D0 + 37 * byRarity));
        return (dwKeyBase << 16) | (3 * dwGroup + dwKind);
    }

    DWORD dwKeyBase;            // +00 the packed type word with its pad: the set keys' high half
    DWORD dwID;                 // +04 set record id
    BYTE  _reserved_008[0x9C];  // +08 .. +0xA3
    DWORD dwItemClassMask;      // +0xA4 the ten CanXxx bytes reinterpreted; = SRefSetItemGroup::dwEquipSlotMask
                                //   (popcounted by SRefSetItemGroup::CountEquipSlots 0x9733C0)
};
C_ASSERT(FIELD_OFFSET(SItemSetRecordView, dwID) == 0x04);
C_ASSERT(FIELD_OFFSET(SItemSetRecordView, dwItemClassMask) == 0xA4);

// Set-item-list bucket (foreign; map at g_gameDataManager +0x708; raw operator new(0x2C)).
struct SSetItemList
{
    DWORD dwKey;        // +00
    DWORD adwItem[10];  // +04 member item ids, 0 = free slot
};
C_ASSERT(sizeof(SSetItemList) == 0x2C);

// Manager lookups (thiscall on g_gameDataManager).
SItemSetRecordView* GameData_GetSetRecord(void* pManager, DWORD dwSetId);           // 0x941280
SSetItemList*       GameData_GetOrCreateSetItemList(void* pManager, DWORD dwKey);   // 0x946D30

// 0x973680 (cdecl): the equipment category bit of an item type word -- the armor pieces by TypeID4
// (1 head, 4 shoulders, 2 chest, 16 legs, 8 hands, 32 feet), 64 a TypeID3 6 weapon, 128 a shield,
// 256 a TypeID3 7 job suit; 0 for anything else. CItemData::Parse uses it when the item's param[6] does
// not override the mask.
static DWORD ClassifyItemType(WORD wTypeWord)
{
    const STypeID type(wTypeWord);
    if ( type.IsArmor() )
    {
        switch ( type.GetTID4() )
        {
        case 1: return 1;
        case 2: return 4;
        case 3: return 2;
        case 4: return 16;
        case 5: return 8;
        case 6: return 32;
        }
    }
    if ( type.IsItem() && type.GetTID2() == 1 && type.GetTID3() == 6 )
        return 64;
    if ( type.IsShield() )                                      // 0x56FAB0
        return 128;
    if ( type.IsItem() && type.GetTID2() == 1 && type.GetTID3() == 7 )
        return 256;
    return 0;
}

// ------------------------------------------------------------------- SItemRecord

// 0x974870 (folded)
SItemRecord::SItemRecord()
{
    // The SObjectDefinition base and the 20 astrParam slots construct themselves. Zero the two POD
    // runs of the extension that surround the string array.
    memset(&dwExt1C0, 0, (char*)&astrParam[0] - (char*)&dwExt1C0);
    memset(&byExt534, 0, (char*)this + sizeof(SItemRecord) - (char*)&byExt534);
}

// 0x973A90 (folded): the string array and the base tear themselves down.
SItemRecord::~SItemRecord()
{
}

// 0x973640
BOOL SItemRecord::HasModelFile() const
{
    if ( !strModelFile.empty() )
        return TRUE;
    if ( !dwOrgObjID )
        return FALSE;
    const SItemRecord* pOrg = g_GlobalDataManager.GetItemData(dwOrgObjID);   // 0x93F5F0
    return pOrg && !pOrg->strModelFile.empty();
}

// ------------------------------------------------------------------- CItemData

// 0x974A00
CItemData::CItemData()
    : m_dwPad4(0)
    , m_pExtra(NULL)
    , m_dwPadC(0)
{
    m_record.dwShopNpcID = 0;       // explicit in the original ctor (already zeroed by the record)
}

// 0x976640 (dtor body); vslot-0 deleting dtor 0x9766C0 runs this then free(this) when flagged.
CItemData::~CItemData()
{
    if (m_pExtra)
    {
        delete m_pExtra;                        // 0x975910, then free
        m_pExtra = NULL;
    }
    // m_record destructs automatically.
}

// 0x975A10
DWORD CItemData::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    m_record.ParseObjectDefinition(pLine, pSeparators);         // 0x972910 shared

    m_record.dwExt1C0 = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwExt1C4 = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwExt1C8 = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwExt1CC = (DWORD)pLine->ReadInt(NULL, true);
    m_record.byExt1D0 = (BYTE)pLine->ReadInt(NULL, true);

    // Set registration.
    m_record.dwSetId = (DWORD)pLine->ReadInt(NULL, true);
    if (m_record.dwSetId)
    {
        SItemSetRecordView* pSet = GameData_GetSetRecord(&g_gameDataManager, m_record.dwSetId);
        if (pSet)                                               // quirk 6: silently skipped if absent
        {
            int nNeed = 1;
            int nIdx = GetEquipSlotFromTypeId(m_record.wTypeBits);          // 0x9DB5E0
            pSet->dwItemClassMask |= (1u << nIdx);
            if (nIdx >= 11)
            {
                pSet->dwItemClassMask |= 0x1000;
                nNeed = 2;                                      // two slots for idx >= 11
            }
            DWORD dwKey;
            if (STypeID(m_record.wTypeBits).IsArmor())   // 0x56FA30
                dwKey = pSet->PackArmorSetKey(m_record.GetTID3(), m_record.byCountryCopy,
                                              (BYTE)m_record.dwExt1C4, m_record.byExt1D0,
                                              (BYTE)m_record.dwRarity);
            else
                dwKey = (pSet->dwKeyBase << 16)
                      | (9 * (m_record.byCountryCopy
                              + 3 * (m_record.byExt1D0 + 37 * m_record.dwRarity)) + 5);
            SSetItemList* pList = GameData_GetOrCreateSetItemList(&g_gameDataManager, dwKey);
            for (int i = 0; i < 10 && nNeed; ++i)
            {
                if (pList->adwItem[i] == m_record.dwID)
                    --nNeed;
                if (pList->adwItem[i] == 0)
                {
                    pList->adwItem[i] = m_record.dwID;
                    --nNeed;
                }
            }
        }
    }

    // Numeric columns rec +0x1D8 .. +0x2B0 (int(F) = read-float-truncate, quirk 1).
    m_record.dwExt1D8 = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.dwExt1DC = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.fExt1E0 = pLine->ReadFloat(NULL, true);
    m_record.fExt1E4 = pLine->ReadFloat(NULL, true);
    m_record.fExt1E8 = pLine->ReadFloat(NULL, true);
    m_record.dwExt1EC = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.dwExt1F0 = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.fExt1F4 = pLine->ReadFloat(NULL, true);
    m_record.fExt1F8 = pLine->ReadFloat(NULL, true);
    m_record.fExt1FC = pLine->ReadFloat(NULL, true);
    m_record.fExt200 = pLine->ReadFloat(NULL, true);
    m_record.dwExt204 = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.dwExt208 = (DWORD)(int)pLine->ReadFloat(NULL, true);
    for (int i = 0; i < 6; ++i)
        m_record.afExt20C[i] = pLine->ReadFloat(NULL, true);
    for (int i = 0; i < 4; ++i)
        m_record.afExt224[i] = pLine->ReadFloat(NULL, true) / 1000.0f;
    for (int i = 0; i < 9; ++i)
        m_record.adwExt234[i] = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 4; ++i)
        m_record.adwExt258[i] = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.fExt268 = pLine->ReadFloat(NULL, true);
    for (int i = 0; i < 4; ++i)
        m_record.adwExt26C[i] = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.fExt27C = pLine->ReadFloat(NULL, true);
    for (int i = 0; i < 8; ++i)
        m_record.afExt280[i] = pLine->ReadFloat(NULL, true) / 1000.0f;
    m_record.dwExt2A0 = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.dwExt2A4 = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.fExt2A8 = pLine->ReadFloat(NULL, true);
    m_record.dwExt2AC = (DWORD)(int)pLine->ReadFloat(NULL, true);
    m_record.dwExt2B0 = (DWORD)(int)pLine->ReadFloat(NULL, true);

    // 20 param slots: (type, string). A string "name:value" is replaced by name; COOLTIME:<hex>
    // sets the cool-time byte and remembers its param type (quirk 2).
    m_record.byCoolTime = 0;
    m_record.dwCoolTimeParamId = 0;
    LWString strToken;
    for (int i = 0; i < 20; ++i)
    {
        m_record.adwParamType[i] = (DWORD)pLine->ReadInt(NULL, true);
        pLine->ReadToken(&strToken, pSeparators, true, false);
        SetRefDataString(&m_record.astrParam[i], strToken.c_str(), REFDATA_FOLDER_NONE);

        LWString& strParam = m_record.astrParam[i];
        if (!strParam.empty())
        {
            size_t nColon = strParam.find(L':');
            if (nColon != LWString::npos && nColon > 0)
            {
                LWString strName = strParam.substr(0, nColon);
                LWString strValue = strParam.substr(nColon + 1);
                strParam = strName;                             // keep only the name part
                if (strName == L"COOLTIME")
                {
                    m_record.byCoolTime = (BYTE)wcstol(strValue.c_str(), NULL, 16);
                    m_record.dwCoolTimeParamId = m_record.adwParamType[i];
                }
            }
        }
    }

    m_record.byExt534 = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byExt535 = (BYTE)pLine->ReadInt(NULL, true);
    m_record.dwExt538 = (DWORD)pLine->ReadInt(NULL, true);

    // Special-item indexing.
    LString strCodeNarrow = WideToLString(m_record.strCodeName);
    RegisterSpecialItem(GetSpecialItemSet(), m_record.dwID, &m_record.wTypeBits, strCodeNarrow);   // 0x9756A0

    // Expression objects: only for a specific item type (tid1/2/3 == 3/3/13, tid4 in {14,15}).
    if (m_record.GetTID1() == 3 && m_record.GetTID2() == 3 && m_record.GetTID3() == 13
        && (m_record.GetTID4() == 14 || m_record.GetTID4() == 15))
    {
        m_pExtra = new SItemExtraData;                                          // 0x24, ctor 0x975850
        for (int i = 1; i <= 4; ++i)
            if (m_record.adwParamType[i] == 1)
            {
                LString strExpr = WideToLString(m_record.astrParam[i]);
                m_pExtra->ParseExpressionObjects(strExpr);                      // 0x82F310
            }
    }

    // Equipment category mask (and visual-change registration).
    if (m_record.GetTID1() == 3 && m_record.GetTID2() == 1)
    {
        m_record.dwItemCategoryMask = ((int)m_record.adwParamType[6] < 0)
            ? ClassifyItemType(m_record.wTypeBits)
            : m_record.adwParamType[6];                         // quirk 3: param[6] overrides
        if (m_record.GetTID3() == 6)
            m_record.dwItemCategoryMask |= 0x40;
        g_charVisualChangeData.AddValidObjectId(m_record.dwID, (int)m_record.dwItemCategoryMask);
    }
    else
    {
        m_record.dwItemCategoryMask = (DWORD)-1;
    }

    return m_record.dwID;
}

// 0x974FA0: CollectReferences. DEFERRED. The only available analysis (CItemData_portanalysis.md
// section 4.3) is explicitly approximate ("decompile is heavy") and its four type branches depend on
// several foreign predicates and on walking the unported expression-object trees of m_pExtra, none
// of whose signatures or payload layout are recoverable without the raw function asm (not in the
// md). Porting it from the approximate description would be invention, not a faithful port. Left as
// a documented defer per PORTING_RULES "the body bytes are genuinely absent" clause; wire up once
// the expression-object family and the 0x925F90 / 0x9461A0 / 0x56FD60 / 0x591EC0 helpers are dumped.
int CItemData::CollectReferences(LVector<SItemReferenceEntry>::Type* /*pOutRefs*/)
{
    return 0;
}
