#pragma once

// CSkillData.h: a static game-data row of the skill table (skilldataenc.txt / skilldata_*.txt),
// sibling of CItemData / CCharacterData. RTTI .?AVCSkillData@@, vftable 1 slot (scalar deleting
// dtor 0x960980). Created by CGlobalDataManager::CreateAndRegisterSkillRecord 0x936E40 (operator
// new(0xAD0), ctor 0x9609E0, ParseRecord 0x9602B0) and filed in its skill map (+0x16C).
//
// Layout from the ctor 0x9609E0 (two 0x3B8 blocks cleared, the record's strings, the two level
// lists), ParseRecord (the record columns), ClearEffects 0x95FC40 (+0x9E0 / +0xA40) and the
// inline accessors 0x95F4D0 (record), 0x95F4E0 (+0x9DC), 0x95F4F0 (+0xAB8).
//
// PARTIAL PORT: the members the skill-index builders of CGlobalDataManager need (ctor, dtor,
// ParseRecord, the record, the level lists, ClearEffects). Still unported (no ported caller yet):
// HasActiveEffects 0x95F510, AccumulateEffects 0x95F690, AppendEffectDescription 0x960B50,
// AppendAccumulatedEffectDescription 0x96B150, BuildMasterySummaryRows 0x96D0E0,
// AppendSkillRequirementText 0x96D7E0, BuildSkillTooltip 0x96E480. The parameter pointer block
// (+0x004) is filled by the free BindSkillParameterPointers 0x9BBCA0 (unported); only the slots a
// ported body reads are named. SSkillDataView (client/SSkillDataView.h) still views this class for
// CICharactor / CICPlayer / CISkillObj (its pRange / pDetectLevels / ... slots).

#include <windows.h>

#include "BSLib/PoolStl.h"          // LString, LWString, LList

class CStringProcessW;
struct STRING_SEPARATORS_W;

// SSkillRecord (0x26C): the skilldata row (record part at CSkillData+0x774, accessor 0x95F4D0;
// CGlobalDataManager::GetSkillData 0x93F5D0 returns it). Columns in file order after the service
// column (the loader reads that one). Member names after the skilldata columns (the server's
// _RefSkill row, ServerCommon/RefRecords.h; the client reads most narrow columns as DWORDs).
// Construction 0x960010 builds only the strings; ParseRecord writes the rest.
struct SSkillRecord
{
    DWORD       dwID;                       // +000 ID
    DWORD       dwGroupID;                  // +004 GroupID (the skill line; one per UI slot)
    LWString    strBasicCode;               // +008 Basic_Code ("SKILL_CH_SWORD_SMASH_A_01")
    LWString    strBasicName;               // +024 Basic_Name
    LWString    strBasicGroup;              // +040 Basic_Group (code name of the skill line)
    DWORD       dwBasicOriginal;            // +05C Basic_Original (0: an original skill)
    BYTE        byBasicLevel;               // +060 Basic_Level
    BYTE        byBasicActivity;            // +061 Basic_Activity (nonzero: the spawn packet carries
                                            //      a token for the skill)
    BYTE        abyPad062[2];
    DWORD       dwBasicChainCode;           // +064 Basic_ChainCode: the next skill of the chain
    DWORD       dwBasicRecycleCost;         // +068
    int         nActionPreparingTime;       // +06C
    int         nActionCastingTime;         // +070
    int         nActionDuration;            // +074 Action_ActionDuration
    int         nActionReuseDelay;          // +078
    int         nActionCoolTime;            // +07C
    int         nActionFlyingSpeed;         // +080
    DWORD       dwActionInterruptable;      // +084
    DWORD       dwActionOverlap;            // +088
    DWORD       dwActionAutoAttackType;     // +08C
    DWORD       dwActionInTown;             // +090
    int         nActionRange;               // +094
    BYTE        byTargetRequired;           // +098
    BYTE        byTargetTypeAnimal;         // +099
    BYTE        byTargetTypeLand;           // +09A
    BYTE        byTargetTypeBuilding;       // +09B
    BYTE        byTargetGroupSelf;          // +09C
    BYTE        byTargetGroupAlly;          // +09D
    BYTE        byTargetGroupParty;         // +09E
    BYTE        byTargetGroupEnemyM;        // +09F
    BYTE        byTargetGroupEnemyP;        // +0A0
    BYTE        byTargetGroupNeutral;       // +0A1
    BYTE        byTargetGroupDontCare;      // +0A2
    BYTE        byTargetEtcSelectDeadBody;  // +0A3
    DWORD       adwReqCommonMastery[2];     // +0A4 ReqCommon_Mastery1 / 2 (mastery ids)
    BYTE        abyReqCommonMasteryLevel[2]; // +0AC ReqCommon_MasteryLevel1 / 2
    BYTE        abyPad0AE[2];
    int         nReqCommonStr;              // +0B0
    int         nReqCommonInt;              // +0B4
    DWORD       adwReqLearnSkill[3];        // +0B8 ReqLearn_Skill1..3 (skill group ids)
    BYTE        abyReqLearnSkillLevel[3];   // +0C4 ReqLearn_SkillLevel1..3
    BYTE        byPad0C7;
    DWORD       dwReqLearnSP;               // +0C8 (nonzero: the skill can be learned, bEnabled)
    DWORD       dwReqLearnRace;             // +0CC
    DWORD       adwReqRestriction[2];       // +0D0 Req_Restriction1 / 2
    DWORD       adwReqCastWeapon[2];        // +0D8 ReqCast_Weapon1 / 2 (CICMonster / CICCos pick
                                            //      the disguise gear by the first one)
    int         nConsumeHP;                 // +0E0
    int         nConsumeMP;                 // +0E4
    WORD        wConsumeHPRatio;            // +0E8
    WORD        wConsumeMPRatio;            // +0EA
    DWORD       dwConsumeWHAN;              // +0EC
    DWORD       dwUISkillTab;               // +0F0
    DWORD       dwUISkillPage;              // +0F4
    DWORD       dwUISkillColumn;            // +0F8 the slot row index of the mastery window
                                            //      (SMasterySlotTable::vecRows)
    DWORD       dwUISkillRow;               // +0FC the slot place in that row
    int         nAIAttackChance;            // +100
    DWORD       dwAISkillType;              // +104
    LString     strUIIconFile;              // +108 UI_IconFile (narrow, "icon\" in front)
    LWString    strUISkillName;             // +124
    LWString    strUISkillToolTip;          // +140
    LWString    strUISkillToolTipDesc;      // +15C
    LWString    strUISkillStudyDesc;        // +178
    int         anParam[50];                // +194 Param1..Param50
    DWORD       dwChainPrevID;              // +25C the skill before this one in its chain
                                            //      (CGlobalDataManager::PropagateSkillChainIds)
    DWORD       dwChainRootID;              // +260 the first skill of the chain
    DWORD       dwIdleEffectId;             // +264 the imbue skill nearest to this one's imbue value
                                            //      (CGlobalDataManager::ResolveRelatedSkill, "T" / "H"
                                            //      SKILL skills only); the skill a disguised monster
                                            //      shows (CICMonster::BuildJobDisguise)
    BYTE        bEnabled;                   // +268 dwReqLearnSP != 0 (ParseRecord; accessor 0x95F4E0)
    BYTE        abyPad269[3];
};

C_ASSERT(FIELD_OFFSET(SSkillRecord, strBasicCode)           == 0x008);
C_ASSERT(FIELD_OFFSET(SSkillRecord, strBasicGroup)          == 0x040);
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwBasicOriginal)        == 0x05C);
C_ASSERT(FIELD_OFFSET(SSkillRecord, byBasicLevel)           == 0x060);
C_ASSERT(FIELD_OFFSET(SSkillRecord, byBasicActivity)        == 0x061);
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwBasicChainCode)       == 0x064);
C_ASSERT(FIELD_OFFSET(SSkillRecord, nActionRange)           == 0x094);
C_ASSERT(FIELD_OFFSET(SSkillRecord, byTargetEtcSelectDeadBody) == 0x0A3);
C_ASSERT(FIELD_OFFSET(SSkillRecord, adwReqCommonMastery)    == 0x0A4);
C_ASSERT(FIELD_OFFSET(SSkillRecord, abyReqCommonMasteryLevel) == 0x0AC);
C_ASSERT(FIELD_OFFSET(SSkillRecord, adwReqLearnSkill)       == 0x0B8);
C_ASSERT(FIELD_OFFSET(SSkillRecord, abyReqLearnSkillLevel)  == 0x0C4);
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwReqLearnSP)           == 0x0C8);
C_ASSERT(FIELD_OFFSET(SSkillRecord, adwReqCastWeapon)       == 0x0D8);
C_ASSERT(FIELD_OFFSET(SSkillRecord, wConsumeHPRatio)        == 0x0E8);
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwUISkillColumn)        == 0x0F8);
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwUISkillRow)           == 0x0FC);
C_ASSERT(FIELD_OFFSET(SSkillRecord, strUIIconFile)          == 0x108);
C_ASSERT(FIELD_OFFSET(SSkillRecord, strUISkillName)         == 0x124);
C_ASSERT(FIELD_OFFSET(SSkillRecord, strUISkillStudyDesc)    == 0x178);
C_ASSERT(FIELD_OFFSET(SSkillRecord, anParam)                == 0x194);
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwChainPrevID)          == 0x25C);
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwChainRootID)          == 0x260);
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwIdleEffectId)         == 0x264);
C_ASSERT(FIELD_OFFSET(SSkillRecord, bEnabled)               == 0x268);
C_ASSERT(sizeof(SSkillRecord) == 0x26C);

// SSkillParamPointers (0x3B8): one pointer per parameter code of the skill, to the value DWORDs
// after the code in anParam (NULL when the skill has no such code); filled by
// BindSkillParameterPointers 0x9BBCA0. Named: the imbue slots CGlobalDataManager::BuildSkillIndexes
// reads (the first value DWORD is a key of the imbue maps).
struct SSkillParamPointers
{
    const DWORD*    apParam000[57];         // +000 .. +0E3
    const DWORD*    pColdImbue1;            // +0E4 (CSkillData +0xE8) COLD_GIGONGTA skills
    const DWORD*    pColdImbue2;            // +0E8 (CSkillData +0xEC) COLD_GIGONGTA skills
    const DWORD*    pLightningImbue;        // +0EC (CSkillData +0xF0) LIGHTNING_GIGONGTA skills
    const DWORD*    pFireImbue;             // +0F0 (CSkillData +0xF4) FIRE_GIGONGTA skills
    const DWORD*    apParam0F4[177];        // +0F4 .. +3B7
};

C_ASSERT(FIELD_OFFSET(SSkillParamPointers, pColdImbue1) == 0x0E4);
C_ASSERT(FIELD_OFFSET(SSkillParamPointers, pFireImbue)  == 0x0F0);
C_ASSERT(sizeof(SSkillParamPointers) == 0x3B8);

class CSkillData
{
public:
    typedef LList<CSkillData*>::Type LevelList;

    // 0x9609E0: both blocks cleared, the record's strings, the two level lists.
    CSkillData();
    // 0x960240 (scalar deleting dtor 0x960980)
    virtual ~CSkillData();                                                     // 0

    // 0x9602B0: the record columns after the service column, then the parameter pointers
    // (BindSkillParameterPointers). Returns the ID.
    DWORD ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

    // 0x95F4D0 (inline)
    SSkillRecord* GetRecord() { return &m_record; }
    // 0x95F4E0 (inline)
    BYTE IsEnabled() const { return m_record.bEnabled; }
    // 0x95F4F0 (inline)
    LevelList* GetPreviousLevels() { return &m_listPreviousLevels; }

    // 0x95FF90: empty both level lists (CGlobalDataManager::RebuildSkillLinks).
    void ClearLevelLinks();
    // 0x96CF90 / 0x96CFD0: append pSkill to the previous / next levels.
    void AddPreviousLevel(CSkillData* pSkill);
    void AddNextLevel(CSkillData* pSkill);
    // 0x95FC40: clear the accumulated effects (+0x3BC block, +0x9E0, +0xA40).
    void ClearEffects();

public:
    SSkillParamPointers m_params;                   // +004 parameter pointers (BindSkillParameterPointers)
    DWORD               m_adwAccumulated[0xEE];     // +3BC accumulated effect values (AccumulateEffects)
    SSkillRecord        m_record;                   // +774
    int                 m_anEffectValue[24];        // +9E0 (ClearEffects)
    BYTE                m_abyEffectFlag[24];        // +A40 (ClearEffects)
    BYTE                m_abyReservedA58[0x60];     // +A58 no ported body touches these
    LevelList           m_listPreviousLevels;       // +AB8 the skills of the line one level lower
    LevelList           m_listNextLevels;           // +AC4 the skills of the line one level higher
};

C_ASSERT(FIELD_OFFSET(CSkillData, m_params)             == 0x004);
C_ASSERT(FIELD_OFFSET(CSkillData, m_adwAccumulated)     == 0x3BC);
C_ASSERT(FIELD_OFFSET(CSkillData, m_record)             == 0x774);
C_ASSERT(FIELD_OFFSET(CSkillData, m_anEffectValue)      == 0x9E0);
C_ASSERT(FIELD_OFFSET(CSkillData, m_abyEffectFlag)      == 0xA40);
C_ASSERT(FIELD_OFFSET(CSkillData, m_listPreviousLevels) == 0xAB8);
C_ASSERT(FIELD_OFFSET(CSkillData, m_listNextLevels)     == 0xAC4);
C_ASSERT(sizeof(CSkillData) == 0xAD0);
