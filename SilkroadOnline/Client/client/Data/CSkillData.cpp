#include "client/Data/CSkillData.h"

#include <string.h>                             // memset

#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW, STRING_SEPARATORS_W
#include "client/RefDataString.h"               // SetRefDataString
#include "client/StringConvert.h"               // WideToLString

// 0x9BBCA0 (free, cdecl; 7180 bytes, unported): point the parameter slots of pSkill at the values
// of the parameter codes in its record's anParam.
void BindSkillParameterPointers(CSkillData* pSkill);

// 0x9609E0. The record's other members are written by ParseRecord.
CSkillData::CSkillData()
{
    memset(&m_params, 0, sizeof(m_params));
    memset(m_adwAccumulated, 0, sizeof(m_adwAccumulated));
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
    memset(m_adwAccumulated, 0, sizeof(m_adwAccumulated));
}
