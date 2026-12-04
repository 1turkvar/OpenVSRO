#include "EquipGearByLevel.h"
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // rand
#include <wchar.h>                              // wcslen
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "BSLib/PoolStl.h"                      // LString, LWString, LVector
#include "GFXFileManager/FileManager.h"         // IFileManager
#include "CCObjAnimation.h"                     // the character model
#include "ICompoundObj.h"                       // the engine model
#include "IResourceMgr.h"                       // AcquireResourceObject
#include "CICharactor.h"
#include "CICUser.h"                            // GetEquipSlotFromTypeId
#include "Data/SObjectDefinition.h"
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "SCObjCharacterView.h"
#include "SItemPaletteEffect.h"

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// Runtime-class records of the IsKindOf tests.
extern BYTE  g_CICUserClassMeta;         // 0x00EF1BC0  CICUser
extern BYTE  g_CICCosClassMeta;          // 0x00EEF6F0  CICCos
extern BYTE  g_CICScriptObjClassMeta;    // 0x00EF1D8C  CICScriptObj
// The file manager of the resource files (its slot 46 is Access).
extern IFileManager* g_pResourceFileManager;   // 0x00EED34C
// The resource manager root (CGlobalObj member getter 0xBC1020 through the thunk 0xBBDA50).
extern char g_resourceManagerRoot;                                                              // 0x01112FB0
extern void* (__thiscall* ResManager_GetMember28)(void* root);                                  // 0xBC1020
// The global-id hash map behind 0xA93A80 (instance 0x0110AF80, unported).
struct SGlobalIdHashMapView;
extern SGlobalIdHashMapView g_globalIdHashMap;   // 0x0110AF80
// The animation-set names of the weapon stances: entries of the runtime LString table at 0xEC6280
// (entry 0 the default set, entry 4 the rider set).
extern LString g_strAnimSetSword;        // 0x00EC629C  entry 1  (CH sword, blade)
extern LString g_strAnimSetSpear;        // 0x00EC62B8  entry 2  (spear, glaive)
extern LString g_strAnimSetBow;          // 0x00EC62D4  entry 3  (bow, crossbow)
extern LString g_strAnimSetStaff;        // 0x00EC630C  entry 5  (staff)
extern LString g_strAnimSetEuSword;      // 0x00EC6328  entry 6  (EU one-handed sword)
extern LString g_strAnimSetTwoHandSword; // 0x00EC6344  entry 7
extern LString g_strAnimSetDagger;       // 0x00EC6360  entry 8
extern LString g_strAnimSetAxe;          // 0x00EC637C  entry 9
extern LString g_strAnimSetHarp;         // 0x00EC6398  entry 10
extern LString g_strAnimSetTwoHandStaff; // 0x00EC63B4  entry 11
extern LString g_strAnimSetDarkStaff;    // 0x00EC63D0  entry 12

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------
extern BYTE  (__thiscall* IsKindOf)(CObj* pObject, const void* pClassMeta);                     // 0xB94B90
extern BYTE  (__thiscall* IsExactKindOf)(CObj* pObject, const void* pClassMeta);                // 0xB94B70
// CCObjCharacter::SetEquipVisual (unported; receiver = the character model; inlined thunk 0x9DAF70).
extern void (__thiscall* CCObjCharacter_SetEquipVisual)(CCObjAnimation* pModel, int nSlot, DWORD dwItemId,
                                                        int nZero1, int nZero2);                // 0xA61010
// The palette effects of an item id (free; receiver = the global-id hash map; NULL when none).
extern LVector<SItemPaletteEffect>::Type* (__thiscall* FindGlobalCharMapValue)(SGlobalIdHashMapView* pMap,
                                                                              DWORD dwItemId);  // 0xA93A80

namespace
{
    const char  s_szScriptObjFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\icscriptobj.cpp";
    const int   kLineUnknownRace    = 183;

    const int   kMaxItemDegree      = 14;
    const int   kNameChars          = 512;
    const int   kRaceChars          = 5;
    const int   kEquipSlotCount     = 13;      // visual slots 0..12
    const int   kStateEquip         = 3;

    // TypeID4 of the weapons with special model files (TryEquipItemByName).
    const BYTE  kWeaponTwoPartA     = 9;
    const BYTE  kWeaponTwoPartB     = 13;
    const BYTE  kWeaponGendered     = 14;
    const char  s_szModelExt[]      = ".bsr";
    const char  s_szLeftSuffix[]    = "_l.bsr";
    const char  s_szRightSuffix[]   = "_r.bsr";
    const char  s_szFemaleSuffix[]  = "_f.bsr";

    // The item degree thresholds (GetItemDegreeFromLevel).
    const int   s_anDegreeLevels[kMaxItemDegree] = { 1, 8, 16, 24, 32, 42, 52, 64, 76, 90, 104, 120, 141, 164 };

    // The weapon kinds of EquipGearByLevelImpl (nWeaponKind 2..15) with their item code-name formats
    // and stance animation set.
    struct SWeaponKind
    {
        const wchar_t*  pszFormat;
        const wchar_t*  pszRareFormat;
        const LString*  pAnimSet;
    };
    const int kFirstWeaponKind = 2;
    const SWeaponKind s_aWeaponKinds[] =
    {
        { L"ITEM_%s_SWORD_%02d_A",     L"ITEM_%s_SWORD_%02d_A_RARE",     &g_strAnimSetSword },        //  2
        { L"ITEM_%s_BLADE_%02d_A",     L"ITEM_%s_BLADE_%02d_A_RARE",     &g_strAnimSetSword },        //  3
        { L"ITEM_%s_SPEAR_%02d_A",     L"ITEM_%s_SPEAR_%02d_A_RARE",     &g_strAnimSetSpear },        //  4
        { L"ITEM_%s_TBLADE_%02d_A",    L"ITEM_%s_TBLADE_%02d_A_RARE",    &g_strAnimSetSpear },        //  5
        { L"ITEM_%s_BOW_%02d_A",       L"ITEM_%s_BOW_%02d_A_RARE",       &g_strAnimSetBow },          //  6
        { L"ITEM_%s_SWORD_%02d_A",     L"ITEM_%s_SWORD_%02d_A_RARE",     &g_strAnimSetEuSword },      //  7
        { L"ITEM_%s_TSWORD_%02d_A",    L"ITEM_%s_TSWORD_%02d_A_RARE",    &g_strAnimSetTwoHandSword }, //  8
        { L"ITEM_%s_AXE_%02d_A",       L"ITEM_%s_AXE_%02d_A_RARE",       &g_strAnimSetAxe },          //  9
        { L"ITEM_%s_DARKSTAFF_%02d_A", L"ITEM_%s_DARKSTAFF_%02d_A_RARE", &g_strAnimSetDarkStaff },    // 10
        { L"ITEM_%s_TSTAFF_%02d_A",    L"ITEM_%s_TSTAFF_%02d_A_RARE",    &g_strAnimSetTwoHandStaff }, // 11
        { L"ITEM_%s_CROSSBOW_%02d_A",  L"ITEM_%s_CROSSBOW_%02d_A_RARE",  &g_strAnimSetBow },          // 12
        { L"ITEM_%s_DAGGER_%02d_A",    L"ITEM_%s_DAGGER_%02d_A_RARE",    &g_strAnimSetDagger },       // 13
        { L"ITEM_%s_HARP_%02d_A",      L"ITEM_%s_HARP_%02d_A_RARE",      &g_strAnimSetHarp },         // 14
        { L"ITEM_%s_STAFF_%02d_A",     L"ITEM_%s_STAFF_%02d_A_RARE",     &g_strAnimSetStaff },        // 15
    };
    const int kWeaponKindCount = sizeof(s_aWeaponKinds) / sizeof(s_aWeaponKinds[0]);

    // The armour parts (a function-static array 0xEF1C48, built on the first call with an armour
    // class, guard bit 0 of 0xEF1CF0): helmet, shoulders, body, legs, hands, feet.
    const int kArmorPartCount = 6;

    IResourceMgr* GetResourceMgr()
    {
        return static_cast<IResourceMgr*>(ResManager_GetMember28(&g_resourceManagerRoot));
    }

    // Load the model file strModel into the character model: 0 when the file does not exist or does
    // not load, else the engine's handle of the attached resource (stored in *pnHandle).
    BOOL AttachModelFile(CICharactor* pChar, LString* pModel, int* pnHandle)
    {
        if (g_pResourceFileManager->Access(pModel->c_str(), 0) != 0)
            return FALSE;
        void* pResource = NULL;
        if (!GetResourceMgr()->AcquireResourceObject(pModel, 0, &pResource))
            return FALSE;
        *pnHandle = pChar->m_pAnimation->m_pAnim->DispatchResourceOperation(pResource, 0, 0);   // slot 15
        return TRUE;
    }
}

// 0x9E2260
int GetItemDegreeFromLevel(int nLevel)
{
    int nDegree;
    for (nDegree = 1; nDegree < kMaxItemDegree; ++nDegree)
    {
        if (nLevel < s_anDegreeLevels[nDegree])
            break;
    }
    return nDegree;
}

// 0x9E3890
int TryEquipItemByName(CICharactor* pChar, int nGender, const wchar_t* pszName, int bAttachEffects)
{
    LWString strName;
    strName.assign(pszName, wcslen(pszName));
    if (strName.empty())
        return 0;
    // 0x9461A0 returns the item's shared SObjectDefinition record (SRefObjectView is its first 8 bytes).
    SObjectDefinition* pItem = reinterpret_cast<SObjectDefinition*>(g_GlobalDataManager.sub_9461A0(strName));
    if (!pItem)
        return 0;

    // A user wears equipment in its visual slots.
    if (IsKindOf(pChar, &g_CICUserClassMeta) && !IsExactKindOf(pChar, &g_CICScriptObjClassMeta)
        && pItem->IsEquipment())
    {
        int nSlot = GetEquipSlotFromTypeId(pItem->wTypeBits);
        if ((unsigned int)nSlot < (unsigned int)kEquipSlotCount)
        {
            CCObjCharacter_SetEquipVisual(pChar->m_pAnimation, nSlot, pItem->dwID, 0, 1);
            return 1;
        }
    }

    // Anything else: attach the item's model file.
    LString strModel(pItem->strModelFile, 0, LString::npos);
    if (strModel.empty())
        return 0;
    if (pItem->IsWeapon())
    {
        BYTE byKind = pItem->GetTID4();
        if (byKind == kWeaponTwoPartA || byKind == kWeaponTwoPartB)
        {
            // A two-part weapon: the left half here, the right half below.
            strModel.resize(strModel.size() - (sizeof(s_szModelExt) - 1));
            strModel.append(s_szLeftSuffix);
            int nLeftHandle;
            if (!AttachModelFile(pChar, &strModel, &nLeftHandle))
                return 0;
            strModel.resize(strModel.size() - (sizeof(s_szLeftSuffix) - 1));
            strModel.append(s_szRightSuffix);
        }
        else if (byKind == kWeaponGendered && nGender == 0)
        {
            strModel.resize(strModel.size() - (sizeof(s_szModelExt) - 1));
            strModel.append(s_szFemaleSuffix);
        }
    }
    int nHandle;
    if (!AttachModelFile(pChar, &strModel, &nHandle))
        return 0;

    if (bAttachEffects)
    {
        DWORD dwItemId = g_GlobalDataManager.GetItemIdByWideName(pszName);
        LVector<SItemPaletteEffect>::Type* pEffects = FindGlobalCharMapValue(&g_globalIdHashMap, dwItemId);
        if (pEffects)
        {
            ICompoundObj* pModel = pChar->m_pAnimation->m_pAnim;
            for (LVector<SItemPaletteEffect>::Type::iterator it = pEffects->begin(); it != pEffects->end(); ++it)
            {
                // ICompoundObj slot 51 takes its pointer arguments as words.
                pModel->ConfigurePaletteModifier(nHandle, reinterpret_cast<int>(&it->strName10),
                                                 reinterpret_cast<int>(&it->strName2C),
                                                 reinterpret_cast<int>(it->abBlock04), 1, it->fParam, 0);
            }
        }
    }
    return 1;
}

// 0x9E3C40
BYTE EquipGearByLevelImpl(CICharactor* pChar, BYTE byRace, int nGender, int nLevel, int nArmorClass,
                          int nWeaponKind, int bRare)
{
    pChar->ClearState(kStateEquip);
    int nDegree = GetItemDegreeFromLevel(nLevel);

    wchar_t szRace[kRaceChars] = L"";
    switch (byRace)
    {
    case 0:
    case 3:
        swprintf_s(szRace, kRaceChars, L"CH");
        break;
    case 1:
        swprintf_s(szRace, kRaceChars, L"EU");
        break;
    default:
        if (!BSAssertDialog(kLineUnknownRace, s_szScriptObjFile, "NULL"))
            __debugbreak();
        break;
    }

    // The weapon: the highest existing degree.
    wchar_t szName[kNameChars];
    const LString* pAnimSet = NULL;
    for (int nTry = nDegree; nTry > 0; --nTry)
    {
        int nIndex = nWeaponKind - kFirstWeaponKind;
        if (nIndex >= 0 && nIndex < kWeaponKindCount)
        {
            const SWeaponKind& kind = s_aWeaponKinds[nIndex];
            swprintf_s(szName, kNameChars, bRare ? kind.pszRareFormat : kind.pszFormat, szRace, nTry);
            pAnimSet = kind.pAnimSet;
        }
        else
        {
            szName[0] = L'\0';
        }
        if (TryEquipItemByName(pChar, nGender, szName, bRare))
        {
            if (pAnimSet && (IsKindOf(pChar, &g_CICUserClassMeta) || IsKindOf(pChar, &g_CICCosClassMeta)))
                reinterpret_cast<SCObjCharacterView*>(pChar->m_pAnimation)->pAnimationSetName = pAnimSet;
            break;
        }
    }

    // The armour set: every part at the highest existing degree.
    if (nArmorClass >= 0)
    {
        static LWString s_astrArmorParts[kArmorPartCount] =
        {
            L"CA", L"SA", L"BA", L"LA", L"AA", L"FA"     // off_D858FC .. off_D858D4
        };
        // BUG(CL-1033): the helmet turns into the hat (HA, off_D858CC) for good on a coin flip.
        if (rand() % 2 == 1)
            s_astrArmorParts[0].assign(L"HA", 2);
        wchar_t chGender = nGender ? L'M' : L'W';
        for (int nPart = 0; nPart < kArmorPartCount; ++nPart)
        {
            for (int nTry = nDegree; nTry > 0; --nTry)
            {
                // Another armour class keeps the previous name (exact).
                switch (nArmorClass)
                {
                case 1:
                    swprintf_s(szName, kNameChars, L"ITEM_%s_%C_CLOTHES_%02d_%s_A", szRace, chGender, nTry,
                               s_astrArmorParts[nPart].c_str());
                    break;
                case 2:
                    swprintf_s(szName, kNameChars, L"ITEM_%s_%C_LIGHT_%02d_%s_A", szRace, chGender, nTry,
                               s_astrArmorParts[nPart].c_str());
                    break;
                case 3:
                    swprintf_s(szName, kNameChars, L"ITEM_%s_%C_HEAVY_%02d_%s_A", szRace, chGender, nTry,
                               s_astrArmorParts[nPart].c_str());
                    break;
                default:
                    break;
                }
                if (TryEquipItemByName(pChar, nGender, szName, 0))
                    break;
            }
        }
    }

    // A shield with the one-handed weapons (CH sword, blade, EU sword, staff).
    switch (nWeaponKind)
    {
    case 2:
    case 3:
    case 7:
    case 15:
        for (int nTry = nDegree; nTry > 0; --nTry)
        {
            swprintf_s(szName, kNameChars, bRare ? L"ITEM_%s_SHIELD_%02d_A_RARE" : L"ITEM_%s_SHIELD_%02d_A",
                       szRace, nTry);
            if (TryEquipItemByName(pChar, nGender, szName, bRare))
                break;
        }
        break;
    default:
        break;
    }

    if (IsExactKindOf(pChar, &g_CICScriptObjClassMeta))
        pChar->m_pAnimation->CCObjAnimation::RefreshAnimation();
    else
        pChar->m_pAnimation->RefreshAnimation();       // slot 8
    return pChar->TryEnterState(kStateEquip, 0);
}
