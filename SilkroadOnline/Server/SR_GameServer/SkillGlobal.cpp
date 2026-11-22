#include "SR_GameServer/skill/SkillGlobal.h"

#include <string.h>
#include <string>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/skill/SkillAction.h"

DWORD g_nSkillParamCount = 1;
const DWORD* g_pSkillParamPos = NULL;
DWORD g_dwSkillActionKind = 0;
DWORD g_adwBasicAttackSkillID[32];
DWORD g_dwChFortressWeaponSkillID = 0;
DWORD g_dwEuFortressWeaponSkillID = 0;
DWORD g_dwAutoMobRefObjID = 0;
std::list<CSkillData*> g_listHarmonySkill;
SKILL_ACTION_ID_POOL g_SkillActionIDPool;

// 0xC82624 (AISkill.cpp): the skill traces are logged.
extern DWORD g_bLogDeadSkill;

SKILL_ACTION_HANDLER g_apfnSkillActionHandler[7] =
{
    CheckSkillPreEngageCondition,       // 0 (0x586700)
    SkillActionHandler_Kind1,           // 1 (0x5857B0)
    NULL,                               // 2
    SkillActionHandler_Kind3,           // 3 (0x5830B0)
    SkillActionHandler_Kind4,           // 4 (0x587260)
    NULL,                               // 5
    NULL,                               // 6
};

namespace
{

const char s_szSkillGlobalFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\skill\\SkillGlobal.cpp";

inline const RefSkill* SkillRow(const CSkillData* pSkill)
{
    return reinterpret_cast<const RefSkill*>(pSkill);
}
inline RefSkill* SkillRow(CSkillData* pSkill)
{
    return reinterpret_cast<RefSkill*>(pSkill);
}
inline const DWORD*& SkillPtr(CSkillData* pSkill, int nOffset)
{
    return *(const DWORD**)((BYTE*)pSkill + nOffset);
}
inline CSkillData*& SkillLink(CSkillData* pSkill, int nOffset)
{
    return *(CSkillData**)((BYTE*)pSkill + nOffset);
}
inline DWORD SkillDword(const CSkillData* pSkill, int nIndex)
{
    return ((const DWORD*)pSkill)[nIndex];
}

// The codes of sub_587630 with a fixed place (the compare tree of the original, sorted): the
// pointer to the values goes to wOffset, then byCount DWORDs (the code included) are skipped.
struct SKILL_PARAM_DEF
{
    DWORD   dwCode;
    WORD    wOffset;
    BYTE    byCount;
    BYTE    byKind;     // SKILLPARAM_*
};

const SKILL_PARAM_DEF s_aParamDef[] =
{
    { 'ao',    0x274, 1, SKILLPARAM_PTR   },
    { 'ar',    0x268, 3, SKILLPARAM_PTR   },
    { 'bl',    0x444, 6, SKILLPARAM_PTR   },
    { 'br',    0x278, 3, SKILLPARAM_FLAGS },
    { 'bu',    0x318, 4, SKILLPARAM_PTR   },
    { 'ca',    0x458, 4, SKILLPARAM_PTR   },
    { 'ck',    0x248, 2, SKILLPARAM_PTR   },
    { 'cr',    0x244, 3, SKILLPARAM_PTR   },
    { 'da',    0x240, 2, SKILLPARAM_PTR   },
    { 'dn',    0x44C, 5, SKILLPARAM_PTR   },
    { 'ds',    0x454, 5, SKILLPARAM_PTR   },
    { 'er',    0x27C, 3, SKILLPARAM_PTR   },
    { 'es',    0x314, 4, SKILLPARAM_PTR   },
    { 'fb',    0x310, 3, SKILLPARAM_PTR   },
    { 'fe',    0x43C, 4, SKILLPARAM_PTR   },
    { 'fz',    0x30C, 3, SKILLPARAM_PTR   },
    { 'hr',    0x24C, 3, SKILLPARAM_PTR   },
    { 'kb',    0x254, 3, SKILLPARAM_PTR   },
    { 'ko',    0x23C, 3, SKILLPARAM_PTR   },
    { 'mc',    0x288, 3, SKILLPARAM_PTR   },
    { 'my',    0x440, 5, SKILLPARAM_PTR   },
    { 'ps',    0x31C, 4, SKILLPARAM_PTR   },
    { 'pw',    0x2B4, 5, SKILLPARAM_FLAGS },
    { 'rt',    0x434, 4, SKILLPARAM_PTR   },
    { 'ru',    0x250, 2, SKILLPARAM_PTR   },
    { 'se',    0x430, 4, SKILLPARAM_PTR   },
    { 'sl',    0x438, 4, SKILLPARAM_PTR   },
    { 'st',    0x450, 4, SKILLPARAM_PTR   },
    { 'tb',    0x474, 5, SKILLPARAM_PTR   },
    { 'zb',    0x320, 3, SKILLPARAM_PTR   },
    { 'att',   0x230, 6, SKILLPARAM_FLAGS },
    { 'dar',   0x26C, 3, SKILLPARAM_FLAGS },
    { 'dru',   0x3E4, 3, SKILLPARAM_PTR   },
    { 'dtt',   0x420, 3, SKILLPARAM_PTR   },
    { 'gdr',   0x4C8, 2, SKILLPARAM_PTR   },
    { 'hpi',   0x2AC, 3, SKILLPARAM_PTR   },
    { 'mom',   0x57C, 5, SKILLPARAM_PTR   },
    { 'mpi',   0x2B0, 3, SKILLPARAM_PTR   },
    { 'msr',   0x590, 3, SKILLPARAM_PTR   },
    { 'nmf',   0x594, 1, SKILLPARAM_PTR   },
    { 'nmh',   0x598, 1, SKILLPARAM_PTR   },
    { 'pao',   0x350, 2, SKILLPARAM_PTR   },
    { 'skc',   0x490, 4, SKILLPARAM_FLAGS },
    { 'spi',   0x584, 2, SKILLPARAM_PTR   },
    { 'abir',  0x3F8, 3, SKILLPARAM_PTR   },
    { 'abnb',  0x41C, 2, SKILLPARAM_PTR   },
    { 'alcu',  0x4B4, 2, SKILLPARAM_PTR   },
    { 'apau',  0x2D8, 3, SKILLPARAM_PTR   },
    { 'apru',  0x2D4, 3, SKILLPARAM_PTR   },
    { 'atca',  0x3BC, 3, SKILLPARAM_PTR   },
    { 'bbuf',  0x360, 1, SKILLPARAM_PTR   },
    { 'bgra',  0x2F8, 3, SKILLPARAM_PTR   },
    { 'bldr',  0x58C, 4, SKILLPARAM_PTR   },
    { 'cbuf',  0x358, 1, SKILLPARAM_PTR   },
    { 'chcr',  0x368, 2, SKILLPARAM_PTR   },
    { 'cmcr',  0x36C, 2, SKILLPARAM_PTR   },
    { 'cnsm',  0x2A0, 4, SKILLPARAM_PTR   },
    { 'cshp',  0x46C, 7, SKILLPARAM_PTR   },
    { 'csit',  0x460, 5, SKILLPARAM_PTR   },
    { 'csmd',  0x468, 5, SKILLPARAM_PTR   },
    { 'csmp',  0x470, 7, SKILLPARAM_PTR   },
    { 'cspd',  0x464, 5, SKILLPARAM_PTR   },
    { 'cssr',  0x45C, 5, SKILLPARAM_PTR   },
    { 'cura',  0x334, 2, SKILLPARAM_PTR   },
    { 'curl',  0x410, 4, SKILLPARAM_PTR   },
    { 'curt',  0x40C, 3, SKILLPARAM_PTR   },
    { 'dcmp',  0x2A8, 2, SKILLPARAM_PTR   },
    { 'dcri',  0x42C, 2, SKILLPARAM_PTR   },
    { 'defp',  0x25C, 4, SKILLPARAM_PTR   },
    { 'defr',  0x260, 3, SKILLPARAM_PTR   },
    { 'dgmp',  0x4CC, 2, SKILLPARAM_PTR   },
    { 'dmgr',  0x418, 5, SKILLPARAM_PTR   },
    { 'dmgt',  0x3DC, 3, SKILLPARAM_PTR   },
    { 'dru2',  0x3E8, 3, SKILLPARAM_FLAGS },
    { 'dtnt',  0x3D0, 3, SKILLPARAM_PTR   },
    { 'dttp',  0x424, 3, SKILLPARAM_PTR   },
    { 'dura',  0x280, 2, SKILLPARAM_PTR   },
    { 'efta',  0x4B0, 1, SKILLPARAM_PTR   },
    { 'eshp',  0x298, 1, SKILLPARAM_PTR   },
    { 'esht',  0x29C, 3, SKILLPARAM_PTR   },
    { 'expi',  0x3EC, 3, SKILLPARAM_PTR   },
    { 'expu',  0x580, 3, SKILLPARAM_PTR   },
    { 'fitp',  0x578, 1, SKILLPARAM_PTR   },
    { 'heal',  0x324, 5, SKILLPARAM_PTR   },
    { 'hide',  0x428, 4, SKILLPARAM_PTR   },
    { 'hitm',  0x2C8, 1, SKILLPARAM_PTR   },
    { 'hntp',  0x48C, 1, SKILLPARAM_PTR   },
    { 'hst2',  0x2BC, 2, SKILLPARAM_PTR   },
    { 'hst3',  0x2C0, 2, SKILLPARAM_PTR   },
    { 'hste',  0x2B8, 2, SKILLPARAM_PTR   },
    { 'hwir',  0x4D0, 2, SKILLPARAM_PTR   },
    { 'hwit',  0x588, 2, SKILLPARAM_PTR   },
    { 'inti',  0x3F4, 3, SKILLPARAM_PTR   },
    { 'irgc',  0x2D0, 3, SKILLPARAM_PTR   },
    { 'lfst',  0x400, 2, SKILLPARAM_PTR   },
    { 'lkag',  0x47C, 3, SKILLPARAM_PTR   },
    { 'lkcp',  0x378, 2, SKILLPARAM_PTR   },
    { 'lkdd',  0x480, 2, SKILLPARAM_PTR   },
    { 'lkdh',  0x3E0, 4, SKILLPARAM_PTR   },
    { 'lkdr',  0x478, 4, SKILLPARAM_FLAGS },
    { 'lks2',  0x374, 1, SKILLPARAM_PTR   },
    { 'lnks',  0x370, 5, SKILLPARAM_PTR   },
    { 'luck',  0x4B8, 2, SKILLPARAM_PTR   },
    { 'mcap',  0x4A8, 3, SKILLPARAM_PTR   },
    { 'mscc',  0x4C0, 2, SKILLPARAM_PTR   },
    { 'msch',  0x4A4, 3, SKILLPARAM_PTR   },
    { 'msid',  0x4C4, 2, SKILLPARAM_PTR   },
    { 'mstc',  0x4BC, 2, SKILLPARAM_PTR   },
    { 'mwdt',  0x3D8, 2, SKILLPARAM_PTR   },
    { 'mwhh',  0x328, 2, SKILLPARAM_PTR   },
    { 'mwhs',  0x404, 2, SKILLPARAM_PTR   },
    { 'mwmh',  0x32C, 2, SKILLPARAM_PTR   },
    { 'mwtt',  0x3C4, 2, SKILLPARAM_PTR   },
    { 'nbuf',  0x35C, 1, SKILLPARAM_PTR   },
    { 'odar',  0x270, 3, SKILLPARAM_FLAGS },
    { 'onff',  0x284, 3, SKILLPARAM_PTR   },
    { 'ovl2',  0x37C, 2, SKILLPARAM_PTR   },
    { 'pcdu',  0x364, 3, SKILLPARAM_PTR   },
    { 'pchr',  0x498, 2, SKILLPARAM_PTR   },
    { 'pdm2',  0x238, 2, SKILLPARAM_PTR   },
    { 'pdmg',  0x234, 2, SKILLPARAM_PTR   },
    { 'php1',  0x348, 1, SKILLPARAM_PTR   },
    { 'pmdg',  0x340, 5, SKILLPARAM_PTR   },
    { 'pmdp',  0x344, 5, SKILLPARAM_PTR   },
    { 'pmhp',  0x338, 5, SKILLPARAM_PTR   },
    { 'pmmp',  0x33C, 5, SKILLPARAM_PTR   },
    { 'pmp1',  0x34C, 1, SKILLPARAM_PTR   },
    { 'pola',  0x304, 3, SKILLPARAM_PTR   },
    { 'puls',  0x384, 2, SKILLPARAM_PTR   },
    { 'pwdt',  0x3D4, 2, SKILLPARAM_PTR   },
    { 'pwtt',  0x3C0, 2, SKILLPARAM_PTR   },
    { 'qest',  0x49C, 5, SKILLPARAM_PTR   },
    { 'rcur',  0x414, 2, SKILLPARAM_PTR   },
    { 'real',  0x300, 4, SKILLPARAM_PTR   },
    { 'reat',  0x2FC, 3, SKILLPARAM_PTR   },
    { 'reqa',  0x3B8, 2, SKILLPARAM_PTR   },
    { 'reqc',  0x39C, 2, SKILLPARAM_PTR   },
    { 'reqn',  0x3B4, 1, SKILLPARAM_PTR   },
    { 'resu',  0x330, 3, SKILLPARAM_PTR   },
    { 'rhru',  0x2A4, 3, SKILLPARAM_PTR   },
    { 'rmut',  0x4AC, 2, SKILLPARAM_PTR   },
    { 'rpkt',  0x2CC, 1, SKILLPARAM_PTR   },
    { 'saps',  0x258, 3, SKILLPARAM_PTR   },
    { 'scls',  0x380, 2, SKILLPARAM_PTR   },
    { 'slcc',  0x494, 1, SKILLPARAM_PTR   },
    { 'spda',  0x264, 3, SKILLPARAM_PTR   },
    { 'stns',  0x448, 4, SKILLPARAM_PTR   },
    { 'stri',  0x3F0, 3, SKILLPARAM_PTR   },
    { 'summ',  0x308, 6, SKILLPARAM_PTR   },
    { 'tant',  0x3C8, 3, SKILLPARAM_PTR   },
    { 'tcmd',  0x488, 3, SKILLPARAM_PTR   },
    { 'tctc',  0x2C4, 1, SKILLPARAM_PTR   },
    { 'tel2',  0x2F0, 3, SKILLPARAM_PTR   },
    { 'tel3',  0x2F4, 3, SKILLPARAM_PTR   },
    { 'tele',  0x2EC, 3, SKILLPARAM_PTR   },
    { 'terd',  0x2DC, 2, SKILLPARAM_PTR   },
    { 'thld',  0x484, 2, SKILLPARAM_PTR   },
    { 'thrd',  0x2E0, 2, SKILLPARAM_PTR   },
    { 'tkss',  0x3FC, 2, SKILLPARAM_PTR   },
    { 'tnt2',  0x3CC, 3, SKILLPARAM_PTR   },
    { 'tpad',  0x2E8, 2, SKILLPARAM_PTR   },
    { 'tpdd',  0x2E4, 2, SKILLPARAM_PTR   },
    { 'tran',  0x408, 3, SKILLPARAM_PTR   },
    { 'trap',  0x4A0, 1, SKILLPARAM_PTR   },
};

// The second value of 'getv' (two DWORDs; the pointer to the second one).
struct SKILL_GETV_DEF
{
    DWORD   dwCode;
    WORD    wOffset;
};

const SKILL_GETV_DEF s_aGetvDef[] =
{
    { 'BDMD',  0x554 },
    { 'BLAT',  0x530 },
    { 'BSHP',  0x534 },
    { 'CBAT',  0x510 },
    { 'CBRA',  0x50C },
    { 'COAT',  0x4F0 },
    { 'DGAA',  0x524 },
    { 'DGAT',  0x51C },
    { 'DGHR',  0x520 },
    { 'DSCR',  0x550 },
    { 'DSER',  0x54C },
    { 'DTAT',  0x528 },
    { 'DTDR',  0x52C },
    { 'E1SA',  0x4D4 },
    { 'E2AA',  0x4DC },
    { 'E2AH',  0x4E0 },
    { 'E2SA',  0x4D8 },
    { 'EAAT',  0x4EC },
    { 'FIAT',  0x4F4 },
    { 'HLAT',  0x560 },
    { 'HLBP',  0x56C },
    { 'HLFS',  0x564 },
    { 'HLMD',  0x55C },
    { 'HLMI',  0x568 },
    { 'HLRU',  0x558 },
    { 'HLSM',  0x570 },
    { 'LIAT',  0x4F8 },
    { 'MAAT',  0x574 },
    { 'MUAT',  0x540 },
    { 'MUCR',  0x548 },
    { 'MUER',  0x544 },
    { 'RPBU',  0x508 },
    { 'RPDU',  0x500 },
    { 'RPTU',  0x504 },
    { 'SAAA',  0x538 },
    { 'STDU',  0x518 },
    { 'STSP',  0x514 },
    { 'TRAA',  0x53C },
    { 'WIMD',  0x4E4 },
    { 'WIRU',  0x4E8 },
};

const SKILL_PARAM_DEF* FindParamDef(DWORD dwCode)
{
    for (size_t i = 0; i < sizeof(s_aParamDef) / sizeof(s_aParamDef[0]); ++i)
    {
        if (s_aParamDef[i].dwCode == dwCode)
            return &s_aParamDef[i];
    }
    return NULL;
}

const SKILL_GETV_DEF* FindGetvDef(DWORD dwCode)
{
    for (size_t i = 0; i < sizeof(s_aGetvDef) / sizeof(s_aGetvDef[0]); ++i)
    {
        if (s_aGetvDef[i].dwCode == dwCode)
            return &s_aGetvDef[i];
    }
    return NULL;
}

// The first free of the five slots at nOffset, NULL when all are taken.
const DWORD** FindFreeSlot(CSkillData* pSkill, int nOffset)
{
    const DWORD** ppSlot = (const DWORD**)((BYTE*)pSkill + nOffset);
    for (int i = 0; i != 5; ++i, ++ppSlot)
    {
        if (!*ppSlot)
            return ppSlot;
    }
    return NULL;
}

// The parameters sub_589D20 / sub_589F10 test (DWORD indices of the skill), in their order.
const int s_anAttackParam[] =
{
    140, 195, 196, 197, 198, 199, 200, 268, 269, 270, 271, 272, 273, 275, 276, 277, 278, 279,
    280, 281, 282, 283, 284, 256, 285, 146, 141, 142, 242, 243, 265, 183, 178, 296, 291, 184,
};
const int s_anStateParam[] =
{
    195, 196, 197, 198, 199, 200, 268, 269, 270, 271, 272, 273, 275, 276, 277, 278, 279, 280,
    281, 282, 283, 284, 285,
};

// The basic attacks of sub_5893E0, in its order.
struct BASIC_ATTACK_DEF
{
    DWORD*      pdwID;
    const char* pszCodeName;
};

const BASIC_ATTACK_DEF s_aBasicAttack[] =
{
    { &g_adwBasicAttackSkillID[1],  "SKILL_PUNCH_01" },
    { &g_adwBasicAttackSkillID[2],  "SKILL_CH_SWORD_BASE_01" },
    { &g_adwBasicAttackSkillID[3],  "SKILL_CH_SWORD_BASE_01" },
    { &g_adwBasicAttackSkillID[6],  "SKILL_CH_BOW_BASE_01" },
    { &g_adwBasicAttackSkillID[4],  "SKILL_CH_SPEAR_BASE_01" },
    { &g_adwBasicAttackSkillID[5],  "SKILL_CH_SPEAR_BASE_01" },
    { &g_adwBasicAttackSkillID[7],  "SKILL_EU_SWORD_BASE_01" },
    { &g_adwBasicAttackSkillID[8],  "SKILL_EU_TSWORD_BASE_01" },
    { &g_adwBasicAttackSkillID[9],  "SKILL_EU_AXE_BASE_01" },
    { &g_adwBasicAttackSkillID[12], "SKILL_EU_CROSSBOW_BASE_01" },
    { &g_adwBasicAttackSkillID[13], "SKILL_EU_DAGGER_BASE_01" },
    { &g_adwBasicAttackSkillID[14], "SKILL_EU_HARP_BASE_01" },
    { &g_adwBasicAttackSkillID[10], "SKILL_EU_WAND_WARLOCK_BASE_01" },
    { &g_adwBasicAttackSkillID[11], "SKILL_EU_STAFF_BASE_01" },
    { &g_adwBasicAttackSkillID[15], "SKILL_EU_WAND_CLERIC_BASE_01" },
    { &g_dwChFortressWeaponSkillID, "SKILL_CH_FORTRESSWEAPON" },
    { &g_dwEuFortressWeaponSkillID, "SKILL_EU_FORTRESSWEAPON" },
};

CReferenceData::RefSkillMap& RefSkills()
{
    return reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapSkill;
}

} // namespace

// sub_587630
INT_PTR SkillData_ParseParams(CSkillData* pSkill)
{
    memset((BYTE*)pSkill + SKILLDATA_PTR_FIRST, 0, SKILLDATA_PTR_SIZE);
    DWORD nCount = 1;
    const DWORD* pPos = (const DWORD*)((BYTE*)pSkill + SKILLDATA_PARAM_FIRST);
    g_nSkillParamCount = 1;
    g_pSkillParamPos = pPos;
    do
    {
        DWORD dwCode = *pPos;
        if (!dwCode)
        {
            ++pPos;
            ++nCount;
        }
        else if (dwCode == 'getv')
        {
            const SKILL_GETV_DEF* pDef = FindGetvDef(pPos[1]);
            if (!pDef)
            {
                // BUG(GS-1191): the code 'getv' is logged, not its unknown second value.
                // BUG(GS-1190): as below, the same code is parsed again for ever.
                LogPrintf(0x2000000, "unknown get param!!! [RefSkill ID: %d, ParamValue: %d]",
                          SkillRow(pSkill)->ID, dwCode);
                // nullsub_1 (ID, Basic_Name, *g_pSkillParamPos): the debug trace of the original.
                BSAssertFail();
                nCount = g_nSkillParamCount;
                pPos = g_pSkillParamPos;
                continue;
            }
            SkillPtr(pSkill, pDef->wOffset) = pPos + 1;
            nCount += 2;
            pPos += 2;
        }
        else if (dwCode == 'efr')
        {
            // The pointer goes to one of three places by the first value; seven DWORDs.
            ++pPos;
            ++nCount;
            switch (*pPos)
            {
            case 1:
                SkillPtr(pSkill, 0x28C) = pPos;
                break;
            case 2:
                SkillPtr(pSkill, 0x290) = pPos;
                break;
            case 3:
                SkillPtr(pSkill, 0x294) = pPos;
                break;
            }
            nCount += 6;
            pPos += 6;
        }
        else if (dwCode == 'reqi' || dwCode == 'setv')
        {
            // Up to five of each: 'reqi' (three DWORDs) at +0x3A0, 'setv' (four) at +0x388.
            ++pPos;
            ++nCount;
            g_nSkillParamCount = nCount;
            g_pSkillParamPos = pPos;
            const DWORD** ppSlot = FindFreeSlot(pSkill, dwCode == 'reqi' ? 0x3A0 : 0x388);
            if (!ppSlot)
            {
                // nullsub_1 (ID, the first value): the debug trace of the original.
                return BSAssertFail();
            }
            *ppSlot = pPos;
            if (dwCode == 'reqi')
            {
                nCount += 2;
                pPos += 2;
            }
            else
            {
                nCount += 3;
                pPos += 3;
            }
        }
        else if (dwCode == 'ssou')
        {
            // The parse ends at the sound parameter.
            ++pPos;
            g_nSkillParamCount = nCount + 1;
            g_pSkillParamPos = pPos;
            SkillPtr(pSkill, 0x354) = pPos;
            return (INT_PTR)pPos;
        }
        else
        {
            const SKILL_PARAM_DEF* pDef = FindParamDef(dwCode);
            if (!pDef)
            {
                // BUG(GS-1190): the count and the position come back from the globals that still
                // hold the unknown code: the loop parses it again for ever.
                LogPrintf(0x2000000, "unknown skill param!!! [RefSkill ID: %d, ParamValue: %d]",
                          SkillRow(pSkill)->ID, dwCode);
                // nullsub_1 (ID, Basic_Name, g_nSkillParamCount + 1, *g_pSkillParamPos): the
                // debug trace of the original.
                BSAssertFail();
                nCount = g_nSkillParamCount;
                pPos = g_pSkillParamPos;
                continue;
            }
            DWORD* pValue = (DWORD*)(pPos + 1);
            SkillPtr(pSkill, pDef->wOffset) = pValue;
            if (pDef->byKind == SKILLPARAM_FLAGS)
            {
                DWORD dwValue = *pValue;
                if (dwValue == 4 || dwValue == 8 || dwValue == 12)
                {
                    *pValue |= 1;
                    *(DWORD*)SkillPtr(pSkill, pDef->wOffset) |= 2;
                }
                else if (dwValue == 1 || dwValue == 2 || dwValue == 3)
                {
                    *pValue |= 4;
                    *(DWORD*)SkillPtr(pSkill, pDef->wOffset) |= 8;
                }
            }
            nCount += pDef->byCount;
            pPos += pDef->byCount;
        }
        g_pSkillParamPos = pPos;
        g_nSkillParamCount = nCount;
    } while (nCount < 50);
    return (INT_PTR)pPos;
}

// sub_589D20
BOOL SkillData_589D20(const CSkillData* pSkill)
{
    if (SkillDword(pSkill, 263))
        return FALSE;
    for (size_t i = 0; i < sizeof(s_anAttackParam) / sizeof(s_anAttackParam[0]); ++i)
    {
        if (SkillDword(pSkill, s_anAttackParam[i]))
            return TRUE;
    }
    return FALSE;
}

// sub_589EE0
BOOL SkillData_589EE0(const CSkillData* pSkill)
{
    return SkillDword(pSkill, 146) || SkillDword(pSkill, 256) || SkillDword(pSkill, 141)
        || SkillDword(pSkill, 142);
}

// sub_589F10
BOOL SkillData_589F10(const CSkillData* pSkill)
{
    if (SkillDword(pSkill, 140))
        return FALSE;
    for (size_t i = 0; i < sizeof(s_anStateParam) / sizeof(s_anStateParam[0]); ++i)
    {
        if (SkillDword(pSkill, s_anStateParam[i]))
            return TRUE;
    }
    return FALSE;
}

// SkillActionHandler (0x589B50)
int SkillActionHandler(int nEvent, CGObjChar* pChar, CSkillAction* pAction)
{
    if (!pAction)
    {
        // nullsub_1: the debug trace of the original.
        return 1;
    }
    CGObj* pObj = GObj_Cast(pChar);
    if (g_bLogDeadSkill)
    {
        LogPrintf(0x3000000, "SkillActionHandler() [target:%s]",
                  pObj->m_pRecord->m_pRefObj->CodeName128.c_str());
    }
    const CSkillData* pSkill = SkillAction_GetSkill(pAction);
    g_dwSkillActionKind = SkillDword(pSkill, 0x168 / 4);
    if (g_dwSkillActionKind == 4)
    {
        if (!nEvent)
        {
            if (pObj->IsPC())
                GObjPC_Disconnect((CGObjPC*)pChar, 4);
            LogPrintf(0x2000001, "Macro Detected! Skill ID: %d, CharName:%s Handler(%d:%d)",
                      SkillRow(SkillAction_GetSkill(pAction))->ID, pObj->GetCharName(),
                      g_dwSkillActionKind, 0);
            return 2;
        }
    }
    else if (g_dwSkillActionKind != 3 && g_dwSkillActionKind >= 7)
    {
        goto NoHandler;
    }
    {
        SKILL_ACTION_HANDLER pfnHandler = g_apfnSkillActionHandler[g_dwSkillActionKind];
        if (pfnHandler)
            return pfnHandler(nEvent, pChar, pAction, 0);
    }
NoHandler:
    if (pObj->IsPC())
        GObjPC_Disconnect((CGObjPC*)pChar, 4);
    LogPrintf(0x2000001, "ActionList empty! Action ID: %d, CharName:%s", g_dwSkillActionKind,
              pObj->GetCharName());
    return 2;
}

// sub_589C60
int GObjChar_589C60(CGObjChar* pChar)
{
    CGObj* pObj = GObj_Cast(pChar);
    // BUG(GS-1192): only the first test checks the pointer; NULL goes on to slot 242.
    if (pObj && pObj->IsMercenary())
        return 1;
    if (pObj->IsSiegeObjectType1())
        return 1;
    if (pObj->IsSiegeObjectType4())
        return 1;
    if (pObj->IsSiegeObjectType3())
        return 1;
    int nResult = pObj->IsMonster();
    if (nResult)
        return 1;
    return nResult;
}

// sub_589CC0
int GObjChar_589CC0(CGObjChar* pChar)
{
    CGObj* pObj = GObj_Cast(pChar);
    // BUG(GS-1192): as sub_589C60.
    if (pObj && pObj->GetLifeState() == 1 && pObj->IsSiegeObjectType1())
        return 1;
    if (pObj->IsSiegeObjectType4())
        return 1;
    if (pObj->IsSiegeObjectType3())
        return 1;
    int nResult = pObj->IsMonster();
    if (nResult)
        return 1;
    return nResult;
}

// sub_5874D0
float GObjChar_GetMonsterClassFactor(CGObjChar* pTarget)
{
    CGObj* pObj = GObj_Cast(pTarget);
    float fFactor;
    switch (pObj->GetMonsterType())
    {
    case 0:
        fFactor = 1.0f;
        break;
    case 1:
        fFactor = 1.3f;
        break;
    default:
        LogPrintf(0x2000001, "Unknown Monster Type Detected!!!!!!!!!!");
        fFactor = 1.0f;
        break;
    }
    if (fFactor < (double)0.1f)
        fFactor = 0.1f;
    else if (fFactor >= 10.0f)
        fFactor = 10.0f;
    switch (pObj->GetMonsterClass())
    {
    case 0:
    case 1:
    case 3:
    case 8:
        return fFactor;
    case 4:
    case 5:
    case 6:
        fFactor = (float)(fFactor * 1.5);
        return fFactor;
    case 7:
        fFactor = (float)(fFactor * (double)1.8f);
        return fFactor;
    default:
        return 1.0f;
    }
}

// sub_5873E0
DWORD SkillActionIDPool_Grow(DWORD nCount)
{
    DWORD dwNext = g_SkillActionIDPool.dwNextID;
    for (DWORD dwID = dwNext; dwID < dwNext + nCount; ++dwID)
    {
        if (dwID)
        {
            g_SkillActionIDPool.deqFree.push_back(dwID);
            dwNext = g_SkillActionIDPool.dwNextID;
        }
    }
    g_SkillActionIDPool.dwNextID = dwNext + nCount;
    return g_SkillActionIDPool.dwNextID;
}

// sub_589390
void SkillData_RegisterHarmony(CSkillData* pSkill)
{
    if (!SkillRow(pSkill)->Basic_Code.compare("SKILL_OP_HARMONY_A_01"))
        g_listHarmonySkill.push_back(pSkill);
}

// sub_5893E0
void SkillSystem_Initialize()
{
    std::list<CSkillData*> lstGroup;
    memset(g_adwBasicAttackSkillID, 0, sizeof(g_adwBasicAttackSkillID));

    for (CReferenceData::RefSkillMap::iterator it = RefSkills().begin(); it != RefSkills().end();
         ++it)
    {
        CSkillData* pSkill = (CSkillData*)it->second;
        RefSkill* pRow = SkillRow(pSkill);
        if (!pRow->ReqCast_Weapon1 || !pRow->ReqCast_Weapon2)
        {
            LogPrintf(0x2000000, "ReqWeapon Error [RefSkill ID: %d]", pRow->ID);
            BSAssertFail();
        }
        pRow->Action_CastingTime += pRow->Action_PreparingTime;
        SkillData_ParseParams(pSkill);
        SkillData_RegisterHarmony(pSkill);
        // 'bu' (+0x318): its second value is 1 .. 140.
        const DWORD* pBu = SkillData_Ptr(pSkill, 0x318);
        if (pBu)
        {
            DWORD dwValue = pBu[2];
            if (!dwValue || dwValue > 0x8C)
                BSAssertFail();
        }
        SkillLink(pSkill, 0x5A4) = NULL;
        SkillLink(pSkill, 0x5A8) = NULL;
        SkillLink(pSkill, 0x5A0) = NULL;
        SkillLink(pSkill, 0x59C) = NULL;
        if (pRow->GroupID)
            lstGroup.push_back(pSkill);
    }

    for (std::list<CSkillData*>::iterator it = lstGroup.begin(); it != lstGroup.end(); ++it)
    {
        CSkillData* pSkill = *it;
        RefSkill* pRow = SkillRow(pSkill);
        for (size_t i = 0; i < sizeof(s_aBasicAttack) / sizeof(s_aBasicAttack[0]); ++i)
        {
            if (!*s_aBasicAttack[i].pdwID
                && !strcmp(pRow->Basic_Code.c_str(), s_aBasicAttack[i].pszCodeName))
            {
                *s_aBasicAttack[i].pdwID = pRow->ID;
            }
        }
        if (pRow->Basic_ChainCode)
        {
            CReferenceData::RefSkillMap& skills = RefSkills();
            CReferenceData::RefSkillMap::iterator itChain = skills.find(pRow->Basic_ChainCode);
            CSkillData* pChain = itChain == skills.end() ? NULL : (CSkillData*)itChain->second;
            SkillLink(pSkill, SKILLDATA_CHAIN) = pChain;
            // BUG(GS-1193): an unknown chain code writes through NULL.
            SkillLink(pChain, SKILLDATA_CHAINED_FROM) = pSkill;
        }
        for (std::list<CSkillData*>::iterator itOther = lstGroup.begin();
             itOther != lstGroup.end(); ++itOther)
        {
            CSkillData* pOther = *itOther;
            const RefSkill* pOtherRow = SkillRow(pOther);
            if (pOtherRow->GroupID && pOtherRow->GroupID == pRow->GroupID)
            {
                if (!SkillLink(pSkill, SKILLDATA_NEXT_LEVEL)
                    && pOtherRow->Basic_Level == pRow->Basic_Level + 1)
                {
                    SkillLink(pSkill, SKILLDATA_NEXT_LEVEL) = pOther;
                }
                if (!SkillLink(pSkill, SKILLDATA_PREV_LEVEL)
                    && pOtherRow->Basic_Level + 1 == pRow->Basic_Level)
                {
                    SkillLink(pSkill, SKILLDATA_PREV_LEVEL) = pOther;
                }
            }
        }
    }
    lstGroup.clear();

    g_SkillActionIDPool.dwGrowCount = 50000;
    SkillActionIDPool_Grow(500000);

    const BYTE* pAutoMob = GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(),
                                                               std::string("MOB_AUTOMOB"));
    if (!pAutoMob && !BSAssertDialog(783, s_szSkillGlobalFile, "pAutoMob"))
        __debugbreak();
    g_dwAutoMobRefObjID = *(const DWORD*)(pAutoMob + 8);
}
