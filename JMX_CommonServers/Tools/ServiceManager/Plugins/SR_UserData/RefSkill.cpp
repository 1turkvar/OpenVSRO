#include "RefSkill.h"
#include "RefDataRead.h"

// 0x10032750
RefSkill::RefSkill()
{
}

// 0x10027160
bool RefSkill::Parse(CRefDataParser& parser)
{
    bool bFound = false;
    REFDATA_SKIP_LONG();    // Service
    REFDATA_READ_LONG(m_dwID, DWORD);
    REFDATA_READ_LONG(m_dwGroupID, DWORD);
    REFDATA_READ_STRING(m_strBasic_Code);
    REFDATA_READ_STRING(m_strBasic_Name);
    REFDATA_READ_STRING(m_strBasic_Group);
    REFDATA_READ_LONG(m_dwBasic_Original, DWORD);
    REFDATA_READ_LONG(m_byBasic_Level, BYTE);
    REFDATA_READ_LONG(m_byBasic_Activity, BYTE);
    REFDATA_READ_LONG(m_dwBasic_ChainCode, DWORD);
    REFDATA_READ_LONG(m_dwBasic_RecycleCost, DWORD);
    REFDATA_READ_LONG(m_dwAction_PreparingTime, DWORD);
    REFDATA_READ_LONG(m_dwAction_CastingTime, DWORD);
    REFDATA_READ_LONG(m_dwAction_ActionDuration, DWORD);
    REFDATA_READ_LONG(m_dwAction_ReuseDelay, DWORD);
    REFDATA_READ_LONG(m_dwAction_CoolTime, DWORD);
    REFDATA_READ_LONG(m_dwAction_FlyingSpeed, DWORD);
    REFDATA_READ_LONG(m_dwAction_Interruptable, DWORD);
    REFDATA_READ_LONG(m_dwAction_Overlap, DWORD);
    REFDATA_READ_LONG(m_dwAction_AutoAttackType, DWORD);
    REFDATA_READ_LONG(m_dwAction_InTown, DWORD);
    REFDATA_READ_LONG(m_dwAction_Range, DWORD);
    REFDATA_READ_LONG(m_byTarget_Required, BYTE);
    REFDATA_READ_LONG(m_byTargetType_Animal, BYTE);
    REFDATA_READ_LONG(m_byTargetType_Land, BYTE);
    REFDATA_READ_LONG(m_byTargetType_Building, BYTE);
    REFDATA_READ_LONG(m_byTargetGroup_Self, BYTE);
    REFDATA_READ_LONG(m_byTargetGroup_Ally, BYTE);
    REFDATA_READ_LONG(m_byTargetGroup_Party, BYTE);
    REFDATA_READ_LONG(m_byTargetGroup_Enemy_M, BYTE);
    REFDATA_READ_LONG(m_byTargetGroup_Enemy_P, BYTE);
    REFDATA_READ_LONG(m_byTargetGroup_Neutral, BYTE);
    REFDATA_READ_LONG(m_byTargetGroup_DontCare, BYTE);
    REFDATA_READ_LONG(m_byTargetEtc_SelectDeadBody, BYTE);
    for (int i = 0; i < 2; ++i)
    {
        REFDATA_READ_LONG(m_adwReqCommon_Mastery[i], DWORD);
    }
    for (int i = 0; i < 2; ++i)
    {
        REFDATA_READ_LONG(m_abyReqCommon_MasteryLevel[i], BYTE);
    }
    REFDATA_READ_LONG(m_dwReqCommon_Str, DWORD);
    REFDATA_READ_LONG(m_dwReqCommon_Int, DWORD);
    for (int i = 0; i < 3; ++i)
    {
        REFDATA_READ_LONG(m_adwReqLearn_Skill[i], DWORD);
    }
    for (int i = 0; i < 3; ++i)
    {
        REFDATA_READ_LONG(m_abyReqLearn_SkillLevel[i], BYTE);
    }
    REFDATA_READ_LONG(m_dwReqLearn_SP, DWORD);
    REFDATA_READ_LONG(m_dwReqLearn_Race, DWORD);
    for (int i = 0; i < 2; ++i)
    {
        REFDATA_READ_LONG(m_adwReq_Restriction[i], DWORD);
    }
    for (int i = 0; i < 2; ++i)
    {
        REFDATA_READ_LONG(m_adwReqCast_Weapon[i], DWORD);
    }
    REFDATA_READ_LONG(m_dwConsume_HP, DWORD);
    REFDATA_READ_LONG(m_dwConsume_MP, DWORD);
    REFDATA_READ_LONG(m_wConsume_HPRatio, WORD);
    REFDATA_READ_LONG(m_wConsume_MPRatio, WORD);
    REFDATA_READ_LONG(m_dwConsume_WHAN, DWORD);
    REFDATA_READ_LONG(m_dwUI_SkillTab, DWORD);
    REFDATA_READ_LONG(m_dwUI_SkillPage, DWORD);
    REFDATA_READ_LONG(m_dwUI_SkillColumn, DWORD);
    REFDATA_READ_LONG(m_dwUI_SkillRow, DWORD);
    REFDATA_READ_STRING(m_strUI_IconFile);
    REFDATA_READ_STRING(m_strUI_SkillName);
    REFDATA_READ_STRING(m_strUI_SkillToolTip);
    REFDATA_READ_STRING(m_strUI_SkillToolTip_Desc);
    REFDATA_READ_STRING(m_strUI_SkillStudy_Desc);
    REFDATA_READ_LONG(m_dwAI_AttackChance, DWORD);
    REFDATA_READ_LONG(m_dwAI_SkillType, DWORD);
    for (int i = 0; i < 50; ++i)
    {
        REFDATA_READ_LONG(m_adwParam[i], DWORD);
    }
    return true;
}
