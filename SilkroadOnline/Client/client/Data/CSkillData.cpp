#include "client/Data/CSkillData.h"

#include <stdio.h>                              // swprintf_s
#include <string.h>                             // memset

#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW, STRING_SEPARATORS_W
#include "client/RefDataString.h"               // SetRefDataString
#include "client/StringConvert.h"               // WideToLString
#include "client/CGlobalDataManager.h"          // g_GlobalDataManager (FindSkillDataOnDemand, FindMasteryData)
#include "client/CTextStringManager.h"          // g_TextStringManager (the tooltip texts)
#include "client/Data/MasteryData.h"            // CMasteryData, SMasteryRecord
#include "client/Data/SSkillTooltipInfo.h"      // SSkillTooltipInfo, SSkillTooltipRow

// 0x9609E0. The record's other members are written by ParseRecord.
CSkillData::CSkillData()
{
    memset(&m_params, 0, sizeof(m_params));
    memset(&m_accumulatedParams, 0, sizeof(m_accumulatedParams));
}

// 0x960240 (scalar deleting dtor 0x960980): the level lists, then the record.
CSkillData::~CSkillData()
{
}

// 0x9602B0
DWORD CSkillData::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_record.dwID      = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwGroupID = (DWORD)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strBasicCode, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strBasicName, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strBasicGroup, strToken.c_str(), REFDATA_FOLDER_NONE);
    m_record.dwBasicOriginal = (DWORD)pLine->ReadInt(NULL, true);
    m_record.byBasicLevel    = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byBasicActivity = (BYTE)pLine->ReadInt(NULL, true);

    m_record.dwBasicChainCode       = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwBasicRecycleCost     = (DWORD)pLine->ReadInt(NULL, true);
    m_record.nActionPreparingTime   = pLine->ReadInt(NULL, true);
    m_record.nActionCastingTime     = pLine->ReadInt(NULL, true);
    m_record.nActionDuration        = pLine->ReadInt(NULL, true);
    m_record.nActionReuseDelay      = pLine->ReadInt(NULL, true);
    m_record.nActionCoolTime        = pLine->ReadInt(NULL, true);
    m_record.nActionFlyingSpeed     = pLine->ReadInt(NULL, true);
    m_record.dwActionInterruptable  = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwActionOverlap        = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwActionAutoAttackType = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwActionInTown         = (DWORD)pLine->ReadInt(NULL, true);
    m_record.nActionRange           = pLine->ReadInt(NULL, true);

    m_record.byTargetRequired          = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetTypeAnimal        = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetTypeLand          = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetTypeBuilding      = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupSelf         = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupAlly         = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupParty        = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupEnemyM       = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupEnemyP       = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupNeutral      = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupDontCare     = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetEtcSelectDeadBody = (BYTE)pLine->ReadInt(NULL, true);

    for (int i = 0; i < 2; ++i)
        m_record.adwReqCommonMastery[i] = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 2; ++i)
        m_record.abyReqCommonMasteryLevel[i] = (BYTE)pLine->ReadInt(NULL, true);
    m_record.nReqCommonStr = pLine->ReadInt(NULL, true);
    m_record.nReqCommonInt = pLine->ReadInt(NULL, true);
    for (int i = 0; i < 3; ++i)
        m_record.adwReqLearnSkill[i] = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 3; ++i)
        m_record.abyReqLearnSkillLevel[i] = (BYTE)pLine->ReadInt(NULL, true);
    m_record.dwReqLearnSP   = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwReqLearnRace = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 2; ++i)
        m_record.adwReqRestriction[i] = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 2; ++i)
        m_record.adwReqCastWeapon[i] = (DWORD)pLine->ReadInt(NULL, true);

    m_record.nConsumeHP      = pLine->ReadInt(NULL, true);
    m_record.nConsumeMP      = pLine->ReadInt(NULL, true);
    m_record.wConsumeHPRatio = (WORD)pLine->ReadInt(NULL, true);
    m_record.wConsumeMPRatio = (WORD)pLine->ReadInt(NULL, true);
    m_record.dwConsumeWHAN   = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwUISkillTab    = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwUISkillPage   = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwUISkillColumn = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwUISkillRow    = (DWORD)pLine->ReadInt(NULL, true);

    // The icon file is a narrow column; the texts are text-table keys.
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUIIconFile, WideToLString(strToken.c_str()).c_str(), REFDATA_FOLDER_ICON);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUISkillName, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUISkillToolTip, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUISkillToolTipDesc, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUISkillStudyDesc, strToken.c_str(), REFDATA_FOLDER_NONE);
    m_record.nAIAttackChance = pLine->ReadInt(NULL, true);
    m_record.dwAISkillType   = (DWORD)pLine->ReadInt(NULL, true);

    for (int i = 0; i < 50; ++i)
        m_record.anParam[i] = pLine->ReadInt(NULL, true);

    // The chain ids are set by CGlobalDataManager::BuildSkillChains.
    m_record.dwChainRootID = 0;
    m_record.dwChainPrevID = 0;
    m_record.bEnabled = (m_record.dwReqLearnSP != 0);
    BindSkillParameterPointers(this);
    return m_record.dwID;
}

// 0x95FF90
void CSkillData::ClearLevelLinks()
{
    m_listPreviousLevels.clear();
    m_listNextLevels.clear();
}

// 0x96CF90
void CSkillData::AddPreviousLevel(CSkillData* pSkill)
{
    m_listPreviousLevels.push_back(pSkill);
}

// 0x96CFD0
void CSkillData::AddNextLevel(CSkillData* pSkill)
{
    m_listNextLevels.push_back(pSkill);
}

// 0x95FC40
void CSkillData::ClearEffects()
{
    for (int i = 0; i < 24; ++i)
    {
        m_anEffectValue[i] = 0;
        m_abyEffectFlag[i] = 0;
    }
    memset(&m_accumulatedParams, 0, sizeof(m_accumulatedParams));
}

// ================================================================================================
// The tooltip builders (0x96B150 .. 0x96E480)
// ================================================================================================

namespace
{
    // The UI text of the text key pszKey.
    const wchar_t* UiText(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // Append pszLine and a line break.
    void AppendLine(LWString* pText, const wchar_t* pszLine)
    {
        pText->append(pszLine);
        pText->append(1, L'\n');
    }

    // The name key of a weapon type of the skill / item tables (ReqCast_Weapon, 'reqi' second value);
    // NULL for the others.
    const wchar_t* WeaponTypeKey(DWORD dwWeaponType)
    {
        switch (dwWeaponType)
        {
        case 2:  return L"PARAM_WEAPON_SWORD";
        case 3:  return L"PARAM_WEAPON_BLADE";
        case 4:  return L"PARAM_WEAPON_SPEAR";
        case 5:  return L"PARAM_WEAPON_TBLADE";
        case 6:  return L"PARAM_WEAPON_BOW";
        case 7:  return L"UIO_NEWCHAR_STT_EU_ONEHANDSWORD";
        case 8:  return L"UIO_NEWCHAR_STT_EU_TWOHANDSWORD";
        case 9:  return L"UIO_NEWCHAR_STT_EU_DUELAXE";
        case 10: return L"UIO_NEWCHAR_STT_EU_DARKSTAFF";
        case 11: return L"UIO_NEWCHAR_STT_EU_TWOHANDSTAFF";
        case 12: return L"UIO_NEWCHAR_STT_EU_CROSSBOW";
        case 13: return L"UIO_NEWCHAR_STT_EU_DAGGER";
        case 14: return L"UIO_NEWCHAR_STT_EU_HARP";
        case 15: return L"UIO_NEWCHAR_STT_EU_ONEHANDSTAFF";
        }
        return NULL;
    }

    // One accumulated effect line of AppendAccumulatedEffectDescription: the effect slot's name key
    // and the parameter code whose values the line shows.
    struct SEffectLine
    {
        const wchar_t*                      pszKey;
        const DWORD* SSkillParamPointers::* pParam;
    };

    // Effect slots 0..4: the imbues (slot 3, 'bu', also shows its level).
    const SEffectLine s_aImbueLines[5] =
    {
        { L"PARAM_FZ", &SSkillParamPointers::pColdImbue1 },
        { L"PARAM_FB", &SSkillParamPointers::pColdImbue2 },
        { L"PARAM_ES", &SSkillParamPointers::pLightningImbue },
        { L"PARAM_BU", &SSkillParamPointers::pFireImbue },
        { L"PARAM_PS", &SSkillParamPointers::pPs },
    };
    const int kFireImbueSlot = 3;

    // Effect slots 5..20: the abnormal states (grade, probability, count, duration).
    const SEffectLine s_aStateLines[16] =
    {
        { L"PARAM_SLEEP",     &SSkillParamPointers::pSe },
        { L"PARAM_ROOT",      &SSkillParamPointers::pRt },
        { L"PARAM_SLOW",      &SSkillParamPointers::pSl },
        { L"PARAM_FEAR",      &SSkillParamPointers::pFe },
        { L"PARAM_MYOPIA",    &SSkillParamPointers::pMy },
        { L"PARAM_BLOOD",     &SSkillParamPointers::pBl },
        { L"PARAM_DN",        &SSkillParamPointers::pDn },
        { L"PARAM_STUN",      &SSkillParamPointers::pSt },
        { L"PARAM_DISEASE",   &SSkillParamPointers::pDs },
        { L"PARAM_CHAOS",     &SSkillParamPointers::pCa },
        { L"PARAM_CURSE_STR", &SSkillParamPointers::pCssr },
        { L"PARAM_CURSE_INT", &SSkillParamPointers::pCsit },
        { L"PARAM_CURSE_PD",  &SSkillParamPointers::pCspd },
        { L"PARAM_CURSE_MD",  &SSkillParamPointers::pCsmd },
        { L"PARAM_CURSE_HP",  &SSkillParamPointers::pCshp },
        { L"PARAM_CURSIE_MP", &SSkillParamPointers::pCsmp },
    };
    const int kFirstStateSlot = 5;
    const int kTimeBombSlot   = 21;     // 'tb'
    const int kKnockbackSlot  = 22;     // 'kb'
    const int kKnockdownSlot  = 23;     // 'ko'

    // Append one requirement row to pInfo->listRows.
    void AddTooltipRow(SSkillTooltipInfo* pInfo, DWORD dwKind, DWORD dwValue, const wchar_t* pszText)
    {
        SSkillTooltipRow row;
        row.dwKind  = dwKind;
        row.dwValue = dwValue;
        row.strText.assign(pszText);
        pInfo->listRows.push_back(row);
    }
}

// 0x96B150
void CSkillData::AppendAccumulatedEffectDescription(LWString* pText, const SSkillParamPointers* pAccumulated)
{
    wchar_t szLine[256];

    for (int nSlot = 0; nSlot < 5; ++nSlot)
    {
        if (!m_abyEffectFlag[nSlot])
            continue;
        const SEffectLine& line   = s_aImbueLines[nSlot];
        const DWORD*       pValue = pAccumulated->*line.pParam;
        if (nSlot == kFireImbueSlot)
            swprintf_s(szLine, 256, L"%s%s %d%% (%d%s %s%d, %s %d)", UiText(line.pszKey),
                       UiText(L"UIIT_STT_PROBABILITY"), m_anEffectValue[nSlot], m_abyEffectFlag[nSlot],
                       UiText(L"UIIT_STT_COUNT"), UiText(L"PARAM_POWER"), pValue[0],
                       UiText(L"UIIT_STT_LEVEL_LV"), pValue[2]);
        else
            swprintf_s(szLine, 256, L"%s%s %d%% (%d%s %s%d)", UiText(line.pszKey),
                       UiText(L"UIIT_STT_PROBABILITY"), m_anEffectValue[nSlot], m_abyEffectFlag[nSlot],
                       UiText(L"UIIT_STT_COUNT"), UiText(L"PARAM_POWER"), pValue[0]);
        AppendLine(pText, szLine);
    }

    for (int i = 0; i < 16; ++i)
    {
        const int nSlot = kFirstStateSlot + i;
        if (!m_abyEffectFlag[nSlot])
            continue;
        const DWORD* pValue = pAccumulated->*s_aStateLines[i].pParam;
        swprintf_s(szLine, 256, L"%s %d%s (%s%d%% %d%s, %.1f%s)", UiText(s_aStateLines[i].pszKey),
                   pValue[2], UiText(L"UIIT_STT_GRADE"), UiText(L"UIIT_STT_PROBABILITY"),
                   m_anEffectValue[nSlot], m_abyEffectFlag[nSlot], UiText(L"UIIT_STT_COUNT"),
                   (double)pValue[0] / 1000.0, UiText(L"PARAM_SECOND"));
        AppendLine(pText, szLine);
    }

    if (m_abyEffectFlag[kTimeBombSlot])
    {
        swprintf_s(szLine, 256, L"%s %d%s (%s%d%% %d%s)", UiText(L"PARAM_TIME_BOMB"),
                   pAccumulated->pTb[2], UiText(L"UIIT_STT_GRADE"), UiText(L"UIIT_STT_PROBABILITY"),
                   m_anEffectValue[kTimeBombSlot], m_abyEffectFlag[kTimeBombSlot],
                   UiText(L"UIIT_STT_COUNT"));
        AppendLine(pText, szLine);
    }
    if (m_abyEffectFlag[kKnockbackSlot])
    {
        swprintf_s(szLine, 256, L"%s %d%% (%d%s)", UiText(L"PARAM_KB"), m_anEffectValue[kKnockbackSlot],
                   m_abyEffectFlag[kKnockbackSlot], UiText(L"UIIT_STT_COUNT"));
        AppendLine(pText, szLine);
    }
    if (m_abyEffectFlag[kKnockdownSlot])
    {
        swprintf_s(szLine, 256, L"%s %d%%(%d%s, %s %d)", UiText(L"PARAM_KO"), m_anEffectValue[kKnockdownSlot],
                   m_abyEffectFlag[kKnockdownSlot], UiText(L"UIIT_STT_COUNT"),
                   UiText(L"UIIT_STT_LEVEL_LV"), m_nKnockdownLevel);
        AppendLine(pText, szLine);
    }
}

// 0x96D0E0
void CSkillData::BuildMasterySummaryRows(SSkillTooltipInfo* pInfo)
{
    wchar_t szRow[256];

    CMasteryData* pMastery = g_GlobalDataManager.FindMasteryData(m_record.adwReqCommonMastery[0]);
    if (pMastery)
    {
        pInfo->listRows.clear();
        swprintf_s(szRow, 256, L"%s : %s Lv %d", UiText(L"PARAM_MASTERY_LEVEL"),
                   g_TextStringManager.GetText(pMastery->GetData()->strNameCode)->c_str(),
                   m_record.abyReqCommonMasteryLevel[0]);
        AddTooltipRow(pInfo, SSkillTooltipRow::KIND_MASTERY, m_record.abyReqCommonMasteryLevel[0], szRow);
    }
    if (m_record.nReqCommonStr)
    {
        swprintf_s(szRow, 256, L"%s : %d", UiText(L"PARAM_STR"), m_record.nReqCommonStr);
        AddTooltipRow(pInfo, SSkillTooltipRow::KIND_STR, m_record.nReqCommonStr, szRow);
    }
    if (m_record.nReqCommonInt)
    {
        swprintf_s(szRow, 256, L"%s : %d", UiText(L"PARAM_INT"), m_record.nReqCommonInt);
        AddTooltipRow(pInfo, SSkillTooltipRow::KIND_INT, m_record.nReqCommonInt, szRow);
    }

    // The previous skills of another skill line, numbered by their place in the whole list.
    bool bOtherLine = false;
    for (LevelList::iterator it = m_listPreviousLevels.begin(); it != m_listPreviousLevels.end(); ++it)
    {
        if ((*it)->GetRecord()->dwGroupID != m_record.dwGroupID)
        {
            bOtherLine = true;
            break;
        }
    }
    if (bOtherLine)
    {
        int nIndex = 1;
        for (LevelList::iterator it = m_listPreviousLevels.begin(); it != m_listPreviousLevels.end();
             ++it, ++nIndex)
        {
            const SSkillRecord* pPrevious = (*it)->GetRecord();
            if (pPrevious->dwGroupID == m_record.dwGroupID)
                continue;
            swprintf_s(szRow, 256, L"%s%d : %s %s %d", UiText(L"PARAM_REQ_PREV_SKILL"), nIndex,
                       g_TextStringManager.GetText(pPrevious->strUISkillName)->c_str(),
                       UiText(L"UIIT_STT_LEVEL_LV"), pPrevious->byBasicLevel);
            AddTooltipRow(pInfo, SSkillTooltipRow::KIND_PREVIOUS, pPrevious->dwID, szRow);
        }
    }

    if (m_record.dwReqLearnSP)
    {
        swprintf_s(szRow, 256, L"%s : %d", UiText(L"PARAM_REQ_SP"), m_record.dwReqLearnSP);
        AddTooltipRow(pInfo, SSkillTooltipRow::KIND_SP, m_record.dwReqLearnSP, szRow);
    }
}

// 0x96D7E0
void CSkillData::AppendSkillRequirementText(SSkillTooltipInfo* pInfo)
{
    wchar_t   szLine[256];
    LWString* pRequirements = &pInfo->strRequirements;

    pRequirements->assign(L"");
    if (m_record.nConsumeHP > 0)
    {
        swprintf_s(szLine, 256, UiText(L"PARAM_REQ_HP"), m_record.nConsumeHP);
        AppendLine(pRequirements, szLine);
    }
    if (m_record.nConsumeMP > 0)
    {
        swprintf_s(szLine, 256, UiText(L"PARAM_REQ_MP"), m_record.nConsumeMP);
        AppendLine(pRequirements, szLine);
    }
    if (m_record.wConsumeHPRatio)
    {
        swprintf_s(szLine, 256, UiText(L"PARAM_REQ_HP_RATIO"), m_record.wConsumeHPRatio);
        AppendLine(pRequirements, szLine);
    }
    if (m_record.wConsumeMPRatio)
    {
        swprintf_s(szLine, 256, UiText(L"PARAM_REQ_MP_RATIO"), m_record.wConsumeMPRatio);
        AppendLine(pRequirements, szLine);
    }

    // The original looks the mastery up here and drops the result.
    g_GlobalDataManager.FindMasteryData(m_record.adwReqCommonMastery[0]);

    // The two weapon types the skill can be cast with (255: none).
    wchar_t aszWeapon[2][128];
    for (int i = 0; i < 2; ++i)
    {
        const wchar_t* pszKey = WeaponTypeKey(m_record.adwReqCastWeapon[i]);
        swprintf_s(aszWeapon[i], 128, L"%s", pszKey ? UiText(pszKey) : L"");
    }
    if (m_record.adwReqCastWeapon[0] != 255)
    {
        if (m_record.adwReqCastWeapon[1] == 255)
            swprintf_s(szLine, 256, L"%s: %s\n", UiText(L"PARAM_REQ_WEAPON_TYPE"), aszWeapon[0]);
        else
            swprintf_s(szLine, 256, L"%s: %s, %s\n", UiText(L"PARAM_REQ_WEAPON_TYPE"), aszWeapon[0],
                       aszWeapon[1]);
        pRequirements->append(szLine);
    }

    // The required items ('reqi'); with 'reqn' all of them are needed.
    LWString strHeader;
    LWString strItems;
    if (m_params.pReqn)
    {
        swprintf_s(szLine, 256, L"%s: ", UiText(L"UIIT_STT_EU_ESSENTIAL_ITEM"));
        pInfo->bEssentialItem = 1;
    }
    else
    {
        swprintf_s(szLine, 256, L"%s: ", UiText(L"UIIT_STT_EU_REQUIRE_ITEM"));
    }
    strHeader.assign(szLine);

    enum { ITEM_NONE, ITEM_WEAPON, ITEM_ARMOR, ITEM_SHIELD, ITEM_ACCESSORY };
    int nItemKind = ITEM_NONE;      // kept from the previous row for an unknown TypeID3
    for (int i = 0; i < 5; ++i)
    {
        const DWORD* pItem = m_params.apReqi[i];   // [0] TypeID3, [1] TypeID4 (0: any)
        if (!pItem)
            continue;
        pInfo->vecRequiredItems.push_back((WORD)(((pItem[0] & 0xFF) << 8) | (pItem[1] & 0xFFFF)));
        if (!strItems.empty())
            strItems.append(L", ");

        const wchar_t* pszKindKey = NULL;
        switch (pItem[0])
        {
        case 1:  pszKindKey = L"UIO_NEWCHAR_STT_CLOTHES";         nItemKind = ITEM_ARMOR;     break;
        case 2:  pszKindKey = L"UIO_NEWCHAR_STT_LIGHT_ARMOR";     nItemKind = ITEM_ARMOR;     break;
        case 3:  pszKindKey = L"UIO_NEWCHAR_STT_HEAVY_ARMOR";     nItemKind = ITEM_ARMOR;     break;
        case 4:  pszKindKey = L"SN_TAB_SHIELD";                   nItemKind = ITEM_SHIELD;    break;
        case 5:  pszKindKey = L"UIIT_CTL_WNETWORK_CH_ACCESSORY";  nItemKind = ITEM_ACCESSORY; break;
        case 6:  pszKindKey = L"SN_TAB_WEAPON";                   nItemKind = ITEM_WEAPON;    break;
        case 9:  pszKindKey = L"UIO_NEWCHAR_STT_EU_ROBE";         nItemKind = ITEM_ARMOR;     break;
        case 10: pszKindKey = L"UIO_NEWCHAR_STT_EU_LIGHT_ARMOR";  nItemKind = ITEM_ARMOR;     break;
        case 11: pszKindKey = L"UIO_NEWCHAR_STT_EU_HEAVY_ARMOR";  nItemKind = ITEM_ARMOR;     break;
        case 12: pszKindKey = L"UIIT_CTL_WNETWORK_EU_ACCESSORY";  nItemKind = ITEM_ACCESSORY; break;
        }
        // The kind name only when no TypeID4 narrows it (an armor row with a TypeID4 shows nothing).
        if (pszKindKey && !pItem[1])
            strItems.append(UiText(pszKindKey));
        if (!pItem[1])
            continue;

        if (nItemKind == ITEM_WEAPON)
        {
            const wchar_t* pszWeaponKey = WeaponTypeKey(pItem[1]);
            if (pszWeaponKey)
                strItems.append(UiText(pszWeaponKey));
        }
        else if (nItemKind == ITEM_SHIELD && (pItem[1] == 1 || pItem[1] == 2))
        {
            strItems.append(UiText(L"UIIT_STT_SHIELD"));
        }
    }
    if (!strItems.empty())
    {
        pInfo->strItemRequirements.append(strHeader + strItems);
        pInfo->strItemRequirements.append(L"\n");
    }
}

// 0x96E480
void CSkillData::BuildSkillTooltip(BYTE nParts, SSkillTooltipInfo* pInfo, BYTE bExtended)
{
    if (nParts & 1)
        AppendSkillRequirementText(pInfo);

    if (nParts & 2)
    {
        LWString* pEffect = &pInfo->strEffect;
        pEffect->assign(L"");

        if (!m_record.dwBasicChainCode)
        {
            AppendEffectDescription(pEffect, bExtended);
            // 'rmut': the effect lines of a related skill follow.
            if (m_params.pRmut && *m_params.pRmut)
            {
                CSkillData* pRelated = g_GlobalDataManager.FindSkillDataOnDemand(*m_params.pRmut);
                if (pRelated)
                    pRelated->AppendEffectDescription(pEffect, bExtended);
            }
        }
        else
        {
            // A chain skill: average the attack over the levels, count the hits, sum the effects.
            wchar_t      szLine[128];
            DWORD        dwRatioSum   = 0;
            DWORD        dwMinSum     = 0;
            DWORD        dwMaxSum     = 0;
            DWORD        dwLevelCount = 0;
            int          nHitCount    = 0;
            bool         bHitMaximum  = false;
            const DWORD* pAttack      = NULL;     // [0] flags, [1] ratio %, [2] min, [3] max
            CSkillData*  pLast        = this;
            szLine[0] = L'\0';

            ClearEffects();
            for (CSkillData* pLevel = this; pLevel; )
            {
                pLast   = pLevel;
                pAttack = pLevel->m_params.pAtt;
                dwRatioSum += pAttack[1];
                dwMinSum   += pAttack[2];
                dwMaxSum   += pAttack[3];
                ++dwLevelCount;
                if (m_params.pMc)
                {
                    if (pLevel->m_params.pMc)
                    {
                        if (pLevel->m_params.pKb || pLevel->m_params.pKo)
                            bHitMaximum = true;
                        nHitCount += pLevel->m_params.pMc[1];
                    }
                }
                else
                {
                    ++nHitCount;
                }
                AccumulateEffects(&pLevel->m_params, &m_accumulatedParams);

                const DWORD dwNext = pLevel->GetRecord()->dwBasicChainCode;
                if (!dwNext)
                    break;
                pLevel = g_GlobalDataManager.FindSkillDataOnDemand(dwNext);
            }

            const wchar_t* pszAttackKey = NULL;
            if (pAttack[0] & 4)
                pszAttackKey = L"PARAM_PA";
            else if (pAttack[0] & 8)
                pszAttackKey = L"PARAM_MA";
            if (pszAttackKey)
            {
                swprintf_s(szLine, 128, L"%s %d~%d (%d%%)", UiText(pszAttackKey), dwMinSum / dwLevelCount,
                           dwMaxSum / dwLevelCount, dwRatioSum / dwLevelCount);
                AppendLine(pEffect, szLine);
            }

            AppendAccumulatedEffectDescription(pEffect, &m_accumulatedParams);

            if (nHitCount)
            {
                if (bHitMaximum)
                    swprintf_s(szLine, 128, L"%s %s %d%s", UiText(L"PARAM_MAX"), UiText(L"PARAM_MC_COUNT"),
                               nHitCount, UiText(L"UIIT_STT_COUNT"));
                else
                    swprintf_s(szLine, 128, L"%s %d%s", UiText(L"PARAM_MC_COUNT"), nHitCount,
                               UiText(L"UIIT_STT_COUNT"));
                AppendLine(pEffect, szLine);
            }

            // The area of the last level ('efr'); the Fire Trap A / B skills show none.
            const DWORD*    pArea   = pLast->m_params.apEfr[0];
            const LWString& strName = pLast->GetRecord()->strUISkillName;
            if (pArea && !(pArea[0] == 3 && (strName == L"SN_SKILL_EU_WIZARD_FIREA_TRAP_A" ||
                                             strName == L"SN_SKILL_EU_WIZARD_FIREA_TRAP_B")))
            {
                const wchar_t* pszAreaKey  = NULL;
                const wchar_t* pszSizeKey  = NULL;
                const wchar_t* pszCountKey = NULL;
                switch (pArea[1])
                {
                case 1:
                    pszAreaKey  = L"UIIT_STT_NEAR_RANGE";
                    pszSizeKey  = L"UIIT_STT_RADIUS";
                    pszCountKey = L"UIIT_STT_SAME_TIME_ATTACK";
                    break;
                case 2:
                    pszAreaKey  = L"UIIT_STT_FRONT_RANGE";
                    pszSizeKey  = L"UIIT_STT_RADIUS";
                    pszCountKey = L"UIIT_STT_SAME_TIME_ATTACK";
                    break;
                case 6:
                    pszAreaKey  = L"UIIT_STT_TRANSITION_RANGE";
                    pszSizeKey  = L"UIIT_STT_DISTANCE";
                    pszCountKey = L"UIIT_STT_TRANSITION_COUNT";
                    break;
                case 3:
                case 4:
                    if (pArea[4])
                        swprintf_s(szLine, 128, L"%s (%s %d), %s %s -%d%%", UiText(L"UIIT_STT_PIERCING_RANGE"),
                                   UiText(L"UIIT_STT_PIERCING_NUM"), pArea[3], UiText(L"UIIT_STT_DAMAGE"),
                                   UiText(L"PARAM_DECREASE"), pArea[4]);
                    else
                        swprintf_s(szLine, 128, L"%s (%s %d)", UiText(L"UIIT_STT_PIERCING_RANGE"),
                                   UiText(L"UIIT_STT_PIERCING_NUM"), pArea[3]);
                    break;
                case 5:
                    swprintf_s(szLine, 128, L" ");
                    break;
                default:
                    // BUG(CL-2119): an unknown area kind appends the line buffer as it is: the previous
                    // line of the tooltip (uninitialised in the original when none was written).
                    break;
                }
                if (pszAreaKey)
                    swprintf_s(szLine, 128, L"%s %s %.1fm (%s %d)", UiText(pszAreaKey), UiText(pszSizeKey),
                               (double)pArea[2] / 10.0, UiText(pszCountKey), pArea[3]);
                AppendLine(pEffect, szLine);
            }

            const DWORD* pDamage = pLast->m_params.pDa;
            if (pDamage && pDamage[0] != 100)
            {
                swprintf_s(szLine, 128, L"%s %d%% %s", UiText(L"PARAM_DA"), pDamage[0] - 100,
                           UiText(L"PARAM_INCREASE"));
                pEffect->append(szLine);
                if (m_params.pReqc && *m_params.pReqc)
                    pEffect->append(UiText(L"PARAM_SKILL_ABILITY_NST"));
                pEffect->append(1, L'\n');
            }

            const DWORD* pCritical = pLast->m_params.pCr;
            if (pCritical)
            {
                if (pCritical[0])
                {
                    swprintf_s(szLine, 128, L"%s %d %s", UiText(L"PARAM_CRITICAL"), pCritical[0],
                               UiText(L"PARAM_INCREASE"));
                    AppendLine(pEffect, szLine);
                }
                if (pCritical[1])
                {
                    swprintf_s(szLine, 128, L"%s %d%% %s", UiText(L"PARAM_CRITICAL"), pCritical[1],
                               UiText(L"PARAM_INCREASE"));
                    AppendLine(pEffect, szLine);
                }
            }

            // BUG(CL-2118): the original tests the last level's 'tnt2' but reads this (the first)
            // level's, which is NULL when only the later levels taunt.
            const DWORD* pTaunt = m_params.pTnt2;
            if (pLast->m_params.pTnt2 && pTaunt)
            {
                if (pTaunt[0])
                {
                    swprintf_s(szLine, 128, L"%s %d", UiText(L"UIIT_STT_EU_TAUNT"), pTaunt[0]);
                    AppendLine(pEffect, szLine);
                }
                if (pTaunt[1])
                {
                    swprintf_s(szLine, 128, L"%s %d%% %s", UiText(L"PARAM_AGGRO"), pTaunt[1],
                               UiText(L"PARAM_INCREASE"));
                    AppendLine(pEffect, szLine);
                }
            }
        }
    }

    if (nParts & 4)
        BuildMasterySummaryRows(pInfo);
}

// ================================================================================================
// BindSkillParameterPointers 0x9BBCA0
// ================================================================================================

namespace
{
    // The codes of the parameter list that are not in the tables below.
    const DWORD PARAM_CODE_EFR  = 'efr';    // the slot by the first value (1..3), 6 values
    const DWORD PARAM_CODE_SETV = 'setv';   // the first free of five slots, 3 values
    const DWORD PARAM_CODE_REQI = 'reqi';   // the first free of five slots, 2 values
    const DWORD PARAM_CODE_GETV = 'getv';   // the slot by the second tag (the first value), 1 value

    // The parameter list: Param2 .. Param50 of the record (Param1 is not a code).
    const int PARAM_FIRST = 1;
    const int PARAM_COUNT = 50;

    // nAdvance: the code and its values (the list position moves by it); PARAM_BIND_LAST: the rest
    // of the list belongs to the code (the scan stops).
    const int PARAM_BIND_LAST = 0;

    struct SParamBinding
    {
        DWORD                               dwCode;
        const DWORD* SSkillParamPointers::* pSlot;
        int                                 nAdvance;
    };

    const SParamBinding s_aParamBindings[] =
    {
        { 'abir', &SSkillParamPointers::pAbir,             3 },
        { 'abnb', &SSkillParamPointers::pAbnb,             2 },
        { 'agac', &SSkillParamPointers::pAgac,             3 },
        { 'alcu', &SSkillParamPointers::pAlcu,             2 },
        { 'ao',   &SSkillParamPointers::pAo,               1 },
        { 'apau', &SSkillParamPointers::pApau,             3 },
        { 'apru', &SSkillParamPointers::pApru,             3 },
        { 'ar',   &SSkillParamPointers::pAr,               3 },
        { 'atca', &SSkillParamPointers::pAtca,             3 },
        { 'att',  &SSkillParamPointers::pAtt,              6 },
        { 'bbuf', &SSkillParamPointers::pBbuf,             1 },
        { 'bcnt', &SSkillParamPointers::pBcnt,             2 },
        { 'bgra', &SSkillParamPointers::pBgra,             3 },
        { 'bl',   &SSkillParamPointers::pBl,               6 },
        { 'bldr', &SSkillParamPointers::pBldr,             5 },
        { 'br',   &SSkillParamPointers::pBr,               3 },
        { 'bu',   &SSkillParamPointers::pFireImbue,        4 },
        { 'ca',   &SSkillParamPointers::pCa,               4 },
        { 'cabf', &SSkillParamPointers::pCabf,             2 },
        { 'cbuf', &SSkillParamPointers::pCbuf,             1 },
        { 'chcr', &SSkillParamPointers::pChcr,             2 },
        { 'chpi', &SSkillParamPointers::pChpi,             2 },
        { 'chst', &SSkillParamPointers::pChst,             2 },
        { 'civi', &SSkillParamPointers::pCivi,             2 },
        { 'ck',   &SSkillParamPointers::pCk,               2 },
        { 'cmcr', &SSkillParamPointers::pCmcr,             2 },
        { 'cnsm', &SSkillParamPointers::pCnsm,             4 },
        { 'cr',   &SSkillParamPointers::pCr,               3 },
        { 'cshp', &SSkillParamPointers::pCshp,             7 },
        { 'csit', &SSkillParamPointers::pCsit,             5 },
        { 'csmd', &SSkillParamPointers::pCsmd,             5 },
        { 'csmp', &SSkillParamPointers::pCsmp,             7 },
        { 'cspd', &SSkillParamPointers::pCspd,             5 },
        { 'cssr', &SSkillParamPointers::pCssr,             5 },
        { 'csum', &SSkillParamPointers::pCsum,             2 },
        { 'cura', &SSkillParamPointers::pCura,             2 },
        { 'curl', &SSkillParamPointers::pCurl,             4 },
        { 'curt', &SSkillParamPointers::pCurt,             3 },
        { 'da',   &SSkillParamPointers::pDa,               2 },
        { 'dac',  &SSkillParamPointers::pDac,              2 },
        { 'dar',  &SSkillParamPointers::pDar,              3 },
        { 'dcmp', &SSkillParamPointers::pDcmp,             2 },
        { 'dcri', &SSkillParamPointers::pDcri,             2 },
        { 'defp', &SSkillParamPointers::pDefp,             4 },
        { 'defr', &SSkillParamPointers::pDefr,             3 },
        { 'dgmp', &SSkillParamPointers::pDgmp,             2 },
        { 'dmgr', &SSkillParamPointers::pDmgr,             5 },
        { 'dmgt', &SSkillParamPointers::pDmgt,             3 },
        { 'dn',   &SSkillParamPointers::pDn,               5 },
        { 'dra2', &SSkillParamPointers::pDra2,             2 },
        { 'dru',  &SSkillParamPointers::pDru,              3 },
        { 'dru2', &SSkillParamPointers::pDru2,             3 },
        { 'ds',   &SSkillParamPointers::pDs,               5 },
        { 'dspl', &SSkillParamPointers::pDspl,             3 },
        { 'dtnt', &SSkillParamPointers::pDtnt,             3 },
        { 'dtt',  &SSkillParamPointers::pDtt,              3 },
        { 'dttp', &SSkillParamPointers::pDttp,             3 },
        { 'dura', &SSkillParamPointers::pDura,             2 },
        { 'efta', &SSkillParamPointers::pEfta,             1 },
        { 'er',   &SSkillParamPointers::pEr,               3 },
        { 'es',   &SSkillParamPointers::pLightningImbue,   4 },
        { 'eshp', &SSkillParamPointers::pEshp,             1 },
        { 'esht', &SSkillParamPointers::pEsht,             3 },
        { 'expi', &SSkillParamPointers::pExpi,             3 },
        { 'expu', &SSkillParamPointers::pExpu,             3 },
        { 'fb',   &SSkillParamPointers::pColdImbue2,       3 },
        { 'fe',   &SSkillParamPointers::pFe,               4 },
        { 'fitp', &SSkillParamPointers::pFitp,             2 },
        { 'fz',   &SSkillParamPointers::pColdImbue1,       3 },
        { 'gdr',  &SSkillParamPointers::pGdr,              2 },
        { 'heal', &SSkillParamPointers::pHeal,             5 },
        { 'hel2', &SSkillParamPointers::pHel2,             5 },
        { 'hide', &SSkillParamPointers::pHide,             4 },
        { 'hitm', &SSkillParamPointers::pHitm,             1 },
        { 'hntp', &SSkillParamPointers::pHntp,             1 },
        { 'hpi',  &SSkillParamPointers::pHpi,              3 },
        { 'hr',   &SSkillParamPointers::pHr,               3 },
        { 'hst2', &SSkillParamPointers::pHst2,             2 },
        { 'hst3', &SSkillParamPointers::pHst3,             2 },
        { 'hste', &SSkillParamPointers::pHste,             2 },
        { 'hwir', &SSkillParamPointers::pHwir,             2 },
        { 'hwit', &SSkillParamPointers::pHwit,             2 },
        { 'iddm', &SSkillParamPointers::pIddm,             2 },
        { 'inti', &SSkillParamPointers::pInti,             3 },
        { 'irgc', &SSkillParamPointers::pIrgc,             3 },
        { 'iwky', &SSkillParamPointers::pIwky,             1 },
        { 'jobs', &SSkillParamPointers::pJobs,             2 },
        { 'kb',   &SSkillParamPointers::pKb,               3 },
        { 'ko',   &SSkillParamPointers::pKo,               3 },
        { 'lfst', &SSkillParamPointers::pLfst,             2 },
        { 'lkag', &SSkillParamPointers::pLkag,             3 },
        { 'lkcp', &SSkillParamPointers::pLkcp,             2 },
        { 'lkdd', &SSkillParamPointers::pLkdd,             2 },
        { 'lkdh', &SSkillParamPointers::pLkdh,             4 },
        { 'lkdr', &SSkillParamPointers::pLkdr,             4 },
        { 'lks2', &SSkillParamPointers::pLks2,             1 },
        { 'lnks', &SSkillParamPointers::pLnks,             5 },
        { 'luck', &SSkillParamPointers::pLuck,             2 },
        { 'mc',   &SSkillParamPointers::pMc,               3 },
        { 'mcap', &SSkillParamPointers::pMcap,             3 },
        { 'mom',  &SSkillParamPointers::pMom,              5 },
        { 'mpi',  &SSkillParamPointers::pMpi,              3 },
        { 'mscc', &SSkillParamPointers::pMscc,             2 },
        { 'msch', &SSkillParamPointers::pMsch,             3 },
        { 'msid', &SSkillParamPointers::pMsid,             2 },
        { 'msr',  &SSkillParamPointers::pMsr,              3 },
        { 'mstc', &SSkillParamPointers::pMstc,             2 },
        { 'mwdt', &SSkillParamPointers::pMwdt,             2 },
        { 'mwhh', &SSkillParamPointers::pMwhh,             2 },
        { 'mwhs', &SSkillParamPointers::pMwhs,             2 },
        { 'mwmh', &SSkillParamPointers::pMwmh,             2 },
        { 'mwtt', &SSkillParamPointers::pMwtt,             2 },
        { 'my',   &SSkillParamPointers::pMy,               5 },
        { 'nbuf', &SSkillParamPointers::pNbuf,             1 },
        { 'nmf',  &SSkillParamPointers::pNmf,              1 },
        { 'nmh',  &SSkillParamPointers::pNmh,              1 },
        { 'odar', &SSkillParamPointers::pOdar,             3 },
        { 'onff', &SSkillParamPointers::pOnff,             3 },
        { 'ovl2', &SSkillParamPointers::pOvl2,             2 },
        { 'pao',  &SSkillParamPointers::pPao,              2 },
        { 'pcdu', &SSkillParamPointers::pPcdu,             3 },
        { 'pchr', &SSkillParamPointers::pPchr,             2 },
        { 'pdm2', &SSkillParamPointers::pPdm2,             2 },
        { 'pdmg', &SSkillParamPointers::pPdmg,             2 },
        { 'php1', &SSkillParamPointers::pPhp1,             1 },
        { 'pls2', &SSkillParamPointers::pPls2,             5 },
        { 'pmdg', &SSkillParamPointers::pPmdg,             5 },
        { 'pmdp', &SSkillParamPointers::pPmdp,             5 },
        { 'pmhp', &SSkillParamPointers::pPmhp,             5 },
        { 'pmmp', &SSkillParamPointers::pPmmp,             5 },
        { 'pmp1', &SSkillParamPointers::pPmp1,             1 },
        { 'pola', &SSkillParamPointers::pPola,             3 },
        { 'ps',   &SSkillParamPointers::pPs,               4 },
        { 'puls', &SSkillParamPointers::pPuls,             2 },
        { 'pw',   &SSkillParamPointers::pPw,               5 },
        { 'pwdt', &SSkillParamPointers::pPwdt,             2 },
        { 'pwtt', &SSkillParamPointers::pPwtt,             2 },
        { 'qest', &SSkillParamPointers::pQest,             5 },
        { 'rcur', &SSkillParamPointers::pRcur,             2 },
        { 'real', &SSkillParamPointers::pReal,             4 },
        { 'reat', &SSkillParamPointers::pReat,             3 },
        { 'reqa', &SSkillParamPointers::pReqa,             2 },
        { 'reqc', &SSkillParamPointers::pReqc,             2 },
        { 'reqn', &SSkillParamPointers::pReqn,             1 },
        { 'resu', &SSkillParamPointers::pResu,             3 },
        { 'rhru', &SSkillParamPointers::pRhru,             3 },
        { 'rmut', &SSkillParamPointers::pRmut,             2 },
        { 'rpkt', &SSkillParamPointers::pRpkt,             1 },
        { 'rsag', &SSkillParamPointers::pRsag,             1 },
        { 'rt',   &SSkillParamPointers::pRt,               4 },
        { 'ru',   &SSkillParamPointers::pRu,               2 },
        { 'saps', &SSkillParamPointers::pSaps,             3 },
        { 'scls', &SSkillParamPointers::pScls,             2 },
        { 'se',   &SSkillParamPointers::pSe,               4 },
        { 'skc',  &SSkillParamPointers::pSkc,              4 },
        { 'sl',   &SSkillParamPointers::pSl,               4 },
        { 'slcc', &SSkillParamPointers::pSlcc,             1 },
        { 'smac', &SSkillParamPointers::pSmac,             3 },
        { 'spda', &SSkillParamPointers::pSpda,             3 },
        { 'spi',  &SSkillParamPointers::pSpi,              2 },
        { 'ssou', &SSkillParamPointers::pSsou,             PARAM_BIND_LAST },
        { 'sstt', &SSkillParamPointers::pSstt,             PARAM_BIND_LAST },
        { 'st',   &SSkillParamPointers::pSt,               4 },
        { 'stns', &SSkillParamPointers::pStns,             4 },
        { 'stri', &SSkillParamPointers::pStri,             3 },
        { 'summ', &SSkillParamPointers::pSumm,             6 },
        { 'tant', &SSkillParamPointers::pTant,             3 },
        { 'tb',   &SSkillParamPointers::pTb,               5 },
        { 'tcmd', &SSkillParamPointers::pTcmd,             3 },
        { 'tctc', &SSkillParamPointers::pTctc,             1 },
        { 'tel2', &SSkillParamPointers::pTel2,             3 },
        { 'tel3', &SSkillParamPointers::pTel3,             3 },
        { 'tel4', &SSkillParamPointers::pTel4,             3 },
        { 'tele', &SSkillParamPointers::pTele,             3 },
        { 'terd', &SSkillParamPointers::pTerd,             2 },
        { 'thld', &SSkillParamPointers::pThld,             2 },
        { 'thrd', &SSkillParamPointers::pThrd,             2 },
        { 'tkss', &SSkillParamPointers::pTkss,             2 },
        { 'tnt2', &SSkillParamPointers::pTnt2,             3 },
        { 'tpad', &SSkillParamPointers::pTpad,             2 },
        { 'tpdd', &SSkillParamPointers::pTpdd,             2 },
        { 'tran', &SSkillParamPointers::pTran,             3 },
        { 'trap', &SSkillParamPointers::pTrap,             1 },
        { 'zb',   &SSkillParamPointers::pZb,               3 },
    };

    // The second tags of 'getv' (the slot points at the tag, the list moves by 2).
    struct SGetvBinding
    {
        DWORD                               dwTag;
        const DWORD* SSkillParamPointers::* pSlot;
    };

    const SGetvBinding s_aGetvBindings[] =
    {
        { 'BDMD', &SSkillParamPointers::pGetvBDMD },
        { 'BLAT', &SSkillParamPointers::pGetvBLAT },
        { 'BSHP', &SSkillParamPointers::pGetvBSHP },
        { 'CBAT', &SSkillParamPointers::pGetvCBAT },
        { 'CBRA', &SSkillParamPointers::pGetvCBRA },
        { 'COAT', &SSkillParamPointers::pGetvCOAT },
        { 'CYAT', &SSkillParamPointers::pGetvCYAT },
        { 'DGAA', &SSkillParamPointers::pGetvDGAA },
        { 'DGAT', &SSkillParamPointers::pGetvDGAT },
        { 'DGHR', &SSkillParamPointers::pGetvDGHR },
        { 'DSCR', &SSkillParamPointers::pGetvDSCR },
        { 'DSER', &SSkillParamPointers::pGetvDSER },
        { 'DTAT', &SSkillParamPointers::pGetvDTAT },
        { 'DTDR', &SSkillParamPointers::pGetvDTDR },
        { 'E1SA', &SSkillParamPointers::pGetvE1SA },
        { 'E2AA', &SSkillParamPointers::pGetvE2AA },
        { 'E2AH', &SSkillParamPointers::pGetvE2AH },
        { 'E2SA', &SSkillParamPointers::pGetvE2SA },
        { 'EAAT', &SSkillParamPointers::pGetvEAAT },
        { 'FIAT', &SSkillParamPointers::pGetvFIAT },
        { 'HLAT', &SSkillParamPointers::pGetvHLAT },
        { 'HLBP', &SSkillParamPointers::pGetvHLBP },
        { 'HLFS', &SSkillParamPointers::pGetvHLFS },
        { 'HLMD', &SSkillParamPointers::pGetvHLMD },
        { 'HLMI', &SSkillParamPointers::pGetvHLMI },
        { 'HLRU', &SSkillParamPointers::pGetvHLRU },
        { 'HLSM', &SSkillParamPointers::pGetvHLSM },
        { 'LIAT', &SSkillParamPointers::pGetvLIAT },
        { 'MAAT', &SSkillParamPointers::pGetvMAAT },
        { 'MUAT', &SSkillParamPointers::pGetvMUAT },
        { 'MUCR', &SSkillParamPointers::pGetvMUCR },
        { 'MUER', &SSkillParamPointers::pGetvMUER },
        { 'RPBU', &SSkillParamPointers::pGetvRPBU },
        { 'RPDU', &SSkillParamPointers::pGetvRPDU },
        { 'RPTU', &SSkillParamPointers::pGetvRPTU },
        { 'SAAA', &SSkillParamPointers::pGetvSAAA },
        { 'STDU', &SSkillParamPointers::pGetvSTDU },
        { 'STSP', &SSkillParamPointers::pGetvSTSP },
        { 'TRAA', &SSkillParamPointers::pGetvTRAA },
        { 'WIMD', &SSkillParamPointers::pGetvWIMD },
        { 'WIRU', &SSkillParamPointers::pGetvWIRU },
    };

    const SParamBinding* FindParamBinding(DWORD dwCode)
    {
        for (size_t i = 0; i < sizeof(s_aParamBindings) / sizeof(s_aParamBindings[0]); ++i)
        {
            if (s_aParamBindings[i].dwCode == dwCode)
                return &s_aParamBindings[i];
        }
        return NULL;
    }

    const SGetvBinding* FindGetvBinding(DWORD dwTag)
    {
        for (size_t i = 0; i < sizeof(s_aGetvBindings) / sizeof(s_aGetvBindings[0]); ++i)
        {
            if (s_aGetvBindings[i].dwTag == dwTag)
                return &s_aGetvBindings[i];
        }
        return NULL;
    }

    // The first empty slot of a five-slot code; NULL when all five are taken.
    const DWORD** FindFreeSlot(const DWORD* apSlots[5])
    {
        for (int i = 0; i < 5; ++i)
        {
            if (!apSlots[i])
                return &apSlots[i];
        }
        return NULL;
    }
}

// 0xEC4AB0 / 0xEEF5E4: the list position and its value pointer, kept in globals by the original
// (written at the end of every call, read nowhere else).
static int          s_nParamIndex  = 1;
static const DWORD* s_pParamCursor = NULL;

// 0x9BBCA0. Every code points its slot at the value after it and moves the position over its
// values; a zero is skipped. BUG(CL-1604): a nonzero value that is not a known code (or a 'getv'
// with an unknown tag) does not move the position, and the scan never ends.
void BindSkillParameterPointers(CSkillData* pSkill)
{
    SSkillParamPointers& params = pSkill->m_params;
    // anParam as the DWORD values the slots point at.
    const DWORD* pParams = reinterpret_cast<const DWORD*>(pSkill->GetRecord()->anParam);

    int nIndex = PARAM_FIRST;
    const DWORD* pCursor = &pParams[nIndex];
    s_nParamIndex  = nIndex;
    s_pParamCursor = pCursor;
    while (nIndex < PARAM_COUNT)
    {
        DWORD dwCode = *pCursor;
        if (!dwCode)
        {
            ++nIndex;
            ++pCursor;
        }
        else if (dwCode == PARAM_CODE_EFR)
        {
            DWORD dwKind = pCursor[1];
            if (dwKind >= 1 && dwKind <= 3)
                params.apEfr[dwKind - 1] = &pCursor[1];
            nIndex += 7;
            pCursor += 7;
        }
        else if (dwCode == PARAM_CODE_SETV || dwCode == PARAM_CODE_REQI)
        {
            ++nIndex;
            ++pCursor;
            bool bSetv = (dwCode == PARAM_CODE_SETV);
            const DWORD** ppSlot = FindFreeSlot(bSetv ? params.apSetv : params.apReqi);
            if (ppSlot)
            {
                *ppSlot = pCursor;
                int nValues = bSetv ? 3 : 2;
                nIndex += nValues;
                pCursor += nValues;
            }
        }
        else if (dwCode == PARAM_CODE_GETV)
        {
            const SGetvBinding* pGetv = FindGetvBinding(pCursor[1]);
            if (pGetv)
            {
                params.*(pGetv->pSlot) = &pCursor[1];
                nIndex += 2;
                pCursor += 2;
            }
        }
        else if (const SParamBinding* pBinding = FindParamBinding(dwCode))
        {
            params.*(pBinding->pSlot) = &pCursor[1];
            if (pBinding->nAdvance == PARAM_BIND_LAST)
            {
                s_nParamIndex  = nIndex + 1;
                s_pParamCursor = &pCursor[1];
                return;
            }
            nIndex += pBinding->nAdvance;
            pCursor += pBinding->nAdvance;
        }
    }
    s_nParamIndex  = nIndex;
    s_pParamCursor = pCursor;
}
