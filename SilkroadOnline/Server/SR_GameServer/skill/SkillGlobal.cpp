
#include <list>
#include <map>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GSkillObject.h"
#include "SR_GameServer/GObjRelationMgr.h"
#include "SR_GameServer/skill/SkillGlobal.h"

#include <string.h>
#include <string>
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/QuestManager.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameEventArg.h"
#include "SR_GameServer/QuestGameServer.h"
#include "SR_GameServer/Quest/NormalEvent.h"
#include "NavMesh_new/RegionManagerBody.h"
#include <math.h>
#include <stdlib.h>
#include <vector>
#include "BSNet/IBSNet.h"
#include "Common/Framework/MassiveMsg.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/FMarketManager.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GCharAutoCommandActor.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCState.h"
#include "SR_GameServer/ZoeZoeRnd.h"
#include <set>
#include "SR_GameServer/Formulae.h"
#include "SR_GameServer/GObjPC_Calls.h"
#include "SR_GameServer/GPackageItem.h"
#include "SR_GameServer/GItem.h"

// ---------------------------------------------------------------------------------------------
// Defined elsewhere

// SkillAction_Kind0.cpp: the handler of the action kind 0 (CheckSkillPreEngageCondition, the
// attacks) and the destination of a moving attack (sub_5862E0).

// SkillAction_Kind3.cpp: the handler of the action kind 3 (sub_5830B0, the buffs and the
// lasting effects) with the tick of a summon (sub_582750) and the end of an action
// (sub_5829D0).

// SkillAction_Kind1.cpp: the handler of the action kind 1 (sub_5857B0, the ranged attacks with
// a projectile: the hit is sent at the end of the casting, the action ends when the projectile
// arrives; a player's 'cnsm' attack uses up ammunition).

// The pieces of the attack result (CheckSkillPreEngageCondition, sub_5857B0) are written with
// the helpers below: the result (+05 its kind, +08 the list of the targets), a target (+08 its
// game ID, +58 the list of its hits) and a hit (+05 its kind; 7 a knock-back with +1A / +1C,
// 0 / 4 / 5 +06 | +20 << 8 and +08, 4 / 5 also +0C and the 12 bytes of the place +0E).
typedef std::list<BYTE*> SkillResultList;

const DWORD* g_pSkillParamPos = NULL;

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

}  // namespace

// ---------------------------------------------------------------------------------------------
// Provided by GS162 / GS189 / GS203: the quest scripts.

// sub_870590 (__cdecl): the quest script data back to its start values.
int QuestScriptData_Reset();

// sub_869B60 (__cdecl): every *.sct file of ./Script/VIETNAM/ loaded into the script state.
int QuestScript_LoadFiles();

// 0xD23718: the script state; sub_976B70 (state in eax, text in edi, GS203): runs the text.
extern void* g_pScriptState;

bool ScriptState_DoString(void** ppState, const char* pszText);

// 0xC82624 (AISkill.cpp): the skill traces are logged.
extern DWORD g_bLogDeadSkill;

namespace
{

typedef std::vector<SKILLOBJ_TARGET> SkillTargetVector;

inline DWORD& ParamDword(BYTE* pParams, int nOffset)
{
    return *(DWORD*)(pParams + nOffset);
}

inline SkillTargetVector& TargetsOf(BYTE* pTargetBlock)
{
    return *(SkillTargetVector*)(pTargetBlock + 0x3C);
}

inline GOBJ_PLACE* PlaceOf(CGObj* pObj)
{
    return (GOBJ_PLACE*)((BYTE*)pObj + 0x7C);
}

// The entry of the 14-byte list +0x4C of a target block: a region and an integer position.
#pragma pack(push, 1)
struct SKILL_TARGET_POS
{
    WORD    wRegionID;      // +00
    int     nX;             // +02
    int     nY;             // +06
    int     nZ;             // +0A
};
#pragma pack(pop)

C_ASSERT(sizeof(SKILL_TARGET_POS) == 14);

// The parameter block of a buff (an action of the skill block).
inline BYTE* BuffParams(void* pBuff)
{
    return SkillAction_Params((CSkillAction*)pBuff);
}

// A DWORD of a parameter as the original converts it (fild, +2^32 below 0).
inline double UnsignedToDouble(DWORD dwValue)
{
    return (double)dwValue;
}

// The ammunition of a 'cnsm' attack of a player: 'cnsm' +8 times 'mc' +4 (one when one is
// left); the new count to the client (0x3201) and the magazine reloaded. FALSE (no change)
// without usable ammunition.
BOOL UseAmmunition(CGObjChar* pChar, const CSkillData* pSkill)
{
    CGObjPC* pPC = (CGObjPC*)pChar;
    CGObj* pAmmo = GObj_Cast(GObjPC_GetAmmo(pPC));
    if (!pAmmo || !pAmmo->IsBullet())
        return FALSE;
    int nCount = GObjPC_GetAmmoCount(pPC);
    int nUsed = (int)SkillData_Ptr(pSkill, SKILLPTR_cnsm)[2];
    const DWORD* pMc = SkillData_Ptr(pSkill, SKILLPTR_mc);
    if (pMc)
        nUsed = pMc[1] * nUsed;
    if (nCount == 1 && nUsed > 1)
        nUsed = 1;
    nCount -= nUsed;
    if (nCount < 0)
        nCount = 0;
    CGObj* pObj = GObj_Cast(pChar);
    CMsg* pMsg = pObj->AllocMsgForPeer(0x3201);
    DWORD dwCount = (WORD)nCount;
    pMsg->WriteBytes(&dwCount, 2);
    pObj->SendMsgToPeer(pMsg);
    GObjPC_AutoReloadMagazine(pPC, nUsed);
    return TRUE;
}

}  // namespace

BYTE QuestManager_Sub580A90(DWORD dwQuestID, Quest::CQuestManager* pMgr)
{
    CQuestBase* pQuest = QuestManager_FindQuest(pMgr, dwQuestID);
    if (!pQuest)
        return 0;
    return pQuest->Slot10();
}

BYTE QuestManager_Sub580AB0(DWORD dwArg1, Quest::CQuestManager* pMgr)
{
    CQuestBase* pQuest = QuestManager_FindQuest(pMgr, dwArg1);
    if (!pQuest)
        return 0;
    return pQuest->Slot11();
}

// The count of the list is read once; the list itself on every step (checked access).
int QuestManager_ResetScripts(Quest::CQuestManager* pMgr)
{
    LogPrintf(0x1000000, "Quest Script Data Reset Start");
    QuestScriptData_Reset();
    QuestScript_LoadFiles();
    ScriptState_DoString(&g_pScriptState, "QUEST_LIST()");
    int nCount = g_pQuestScriptData->m_ListB.m_nCount;
    for (int i = 0; i < nCount; ++i)
    {
        const BYTE* pRow = QuestManager_FindQuestByCodeName(
            g_pQuestScriptData->m_ListB.m_vecName.at(i).c_str(), pMgr);
        if (!pRow)
            continue;
        const RefQuest* pRef = (const RefQuest*)pRow;
        // BUG(GS-1172): a listed quest without a quest object is used as NULL.
        CQuestBase* pQuest = QuestManager_FindQuest(pMgr, pRef->ID);
        pQuest->OnScriptReset13(pRef->ID, pRef->CodeName.c_str());
        pQuest->OnScriptReset14(pRef->ID, pRef->CodeName.c_str());
    }
    return LogPrintf(0x1000000, "Quest Script Data Reset End");
}

// sub_582750 (character in eax, action pushed): the summoned object (+0x64 of the parameter
// block, +08 its start, +0C its last tick, +10 its target) hits its target with the fixed damage
// of 'summ' every interval while the target lives; a target that is gone is dropped. The eax of
// the original (the result of the last call) is not used by sub_5830B0.
void SkillAction_SummonTick(CGObjChar* pChar, CSkillAction* pAction)
{
    BYTE* pSummon = *(BYTE**)(SkillAction_Params(pAction) + 0x64);
    if (!pSummon)
        BSAssertFail();
    DWORD* pdwTargetID = (DWORD*)(pSummon + 0x10);
    if (!*pdwTargetID)
        return;
    CGObjChar* pTarget = (CGObjChar*)Game_FindObjectByID(*pdwTargetID);
    CGObj* pTargetObj = GObj_Cast(pTarget);
    if (!pTarget || !pTargetObj->IsChar() || pTargetObj->IsSiegeStruct()
        || pTargetObj->GetLifeState() != 1)
    {
        *pdwTargetID = 0;
        return;
    }
    const DWORD* pSumm = SkillData_Ptr(SkillAction_GetSkill(pAction), SKILLPTR_summ);
    if (GetTickCount() - *(DWORD*)(pSummon + 0xC) < pSumm[2])
        return;
    pSumm = SkillData_Ptr(SkillAction_GetSkill(pAction), SKILLPTR_summ);
    if (GetTickCount() - *(DWORD*)(pSummon + 8) > pSumm[2])
        return;
    *(DWORD*)(pSummon + 0xC) = GetTickCount();

    CGObj* pObj = GObj_Cast(pChar);
    CGCharSkillBlock* pSkillBlock = &pChar->m_SkillBlock;
    const CSkillData* pSkill = pSkillBlock->FindUsableSkill(pObj->vf347());
    if (!pSkill)
        BSAssertFail();
    const FORMULA_FIXED_DAMAGE* pDamage = (const FORMULA_FIXED_DAMAGE*)SkillData_Ptr(
        SkillAction_GetSkill(pAction), SKILLPTR_summ);
    DWORD dwPhy = (WORD)GetSingleton_CFormulae()->CalcPhyFixedDamage(
        pTarget, pChar, pDamage, pChar->m_SkillBlock.GetSkillMasteryLevel(pSkill));
    pDamage = (const FORMULA_FIXED_DAMAGE*)SkillData_Ptr(SkillAction_GetSkill(pAction),
                                                         SKILLPTR_summ);
    DWORD dwDamage = (WORD)(GetSingleton_CFormulae()->CalcMagFixedDamage(
        pTarget, pChar, pDamage, pChar->m_SkillBlock.GetSkillMasteryLevel(pSkill)) + dwPhy);
    if (!(WORD)dwDamage)
        dwDamage = 1;
    if (pTargetObj->IsMonster())
    {
        DWORD dwRefObjID = pTargetObj->GetRefObjID();
        if (GetSingleton_D6A9B4()->HasRefObj(dwRefObjID) == 1)
        {
            dwRefObjID = pTargetObj->GetRefObjID();
            dwDamage = GetSingleton_D6A9B4()->GetFixedDamage(dwRefObjID);
        }
    }
    pTargetObj->GetCurHP();
    pTarget->TakeDamage((int)pChar, (WORD)dwDamage, (WORD)dwDamage, 1, 0);
    pTargetObj->GetCurHP();
    if (pTargetObj->GetLifeState() == 2 || pTargetObj->GetLifeState() == 3)
        dwDamage |= 0x8000;
    CMsg* pMsg = GameMsg_Alloc(0x30D1);
    pMsg->WriteBytes(SkillAction_Params(pAction) + 0xC, 4);
    pMsg->WriteBytes(pdwTargetID, 4);
    pMsg->WriteBytes(&dwDamage, 2);
    GObj_SendToRegion(pChar, pMsg);
}

// sub_5829D0 (__cdecl): the end of an action (its +0x20 state 1 done, 2 cancelled): the
// summoned object or the area buff it spread is taken back, the marks of the parameters on the
// skill block are cleared, HP / MP above the 'chcr' / 'cmcr' share are cut. Always 3.
int SkillAction_End(CGObjChar* pChar, CSkillAction* pAction)
{
    BYTE* pParams = SkillAction_Params(pAction);
    BYTE* pSummon = *(BYTE**)(pParams + 0x68);
    BYTE* pArea = *(BYTE**)(pParams + 0x6C);
    const CSkillData* pSkill = *(const CSkillData**)(pParams + 8);
    CGCharSkillBlock* pSkillBlock = &pChar->m_SkillBlock;
    CGObj* pObj = GObj_Cast(pChar);
    DWORD dwReset = SkillRow(pSkill)->Action_Overlap;

    if (pSummon)
    {
        if (SkillAction_Params(pAction)[0x20] == 2)
        {
            *(DWORD*)(pSummon + 0x10) = 0;
            ParamDword(SkillAction_Params(pAction), 0x68) = 0;
        }
        else
        {
            dwReset = 0;
            if (SkillData_Ptr(pSkill, SKILLPTR_hntp))
            {
                GObjRelationMgr_ReleaseRelation(&pChar->m_RelationMgr,
                                                *(CGObjRelation**)(pSummon + 0x38));
            }
            if (*(DWORD*)(pSummon + 0x10))
            {
                CGObj* pTarget = (CGObj*)Game_FindObjectByID(*(DWORD*)(pSummon + 0x10));
                if (pTarget)
                {
                    if (pTarget->IsSkillObject())
                    {
                        pTarget->SetLifeState(3, 0xFF, 0.0f);
                    }
                    else
                    {
                        void* pBuff = ((CGObjChar*)pTarget)->m_SkillBlock.FindBuff(
                            SkillRow(pSkill)->ID, *(DWORD*)(pSummon + 0x18));
                        if (pBuff)
                        {
                            Buff_End(pBuff, 1);
                            ParamDword(BuffParams(pBuff), 0x68) = 0;
                        }
                    }
                }
            }
        }
    }
    else if (pArea)
    {
        std::set<DWORD>& setTarget = *(std::set<DWORD>*)(pArea + 0x14);
        if (SkillAction_Params(pAction)[0x20] == 2)
        {
            setTarget.erase(pObj->m_dwGameID);
            ParamDword(SkillAction_Params(pAction), 0x6C) = 0;
        }
        else
        {
            for (std::set<DWORD>::iterator it = setTarget.begin(); it != setTarget.end(); ++it)
            {
                CGObj* pTarget = (CGObj*)Game_FindObjectByID(*it);
                if (pTarget && pTarget != pObj)
                {
                    void* pBuff = ((CGObjChar*)pTarget)->m_SkillBlock.FindBuff(
                        SkillRow(pSkill)->ID, 0);
                    if (pBuff)
                    {
                        Buff_End(pBuff, 0);
                        ParamDword(BuffParams(pBuff), 0x6C) = 0;
                    }
                }
            }
        }
    }

    BYTE byState = SkillAction_Params(pAction)[0x20];
    if (byState == 1)
    {
        const DWORD* pSkc = SkillData_Ptr(pSkill, SKILLPTR_skc);
        if (pSkc && *pSkc)
            pSkillBlock->RemoveBreakable(pAction);
        if (SkillData_Ptr(pSkill, SKILLPTR_rpkt))
            pSkillBlock->m_pAction1F8 = NULL;
        if (SkillData_Ptr(pSkill, SKILLPTR_dgmp))
            pSkillBlock->m_pManaShieldBuff = NULL;
    }
    else if (byState == 2)
    {
        const DWORD* pOvl2 = SkillData_Ptr(pSkill, SKILLPTR_ovl2);
        if (pOvl2)
            dwReset = *pOvl2;
        if (SkillData_Ptr(pSkill, SKILLPTR_lnks))
        {
            if (SkillData_Ptr(pSkill, SKILLPTR_lkdr))
                pSkillBlock->RemoveLink(pAction);
            else if (SkillData_Ptr(pSkill, SKILLPTR_lkdh))
                pSkillBlock->RemovePartyLink(pAction);
            else if (SkillData_Ptr(pSkill, SKILLPTR_lkdd))
                pSkillBlock->m_pPartySplitBuff = NULL;
            else if (SkillData_Ptr(pSkill, SKILLPTR_lkag))
                pSkillBlock->m_pLink = NULL;
            else if (SkillData_Ptr(pSkill, SKILLPTR_abnb))
                pSkillBlock->m_pAbnormalReturnBuff = NULL;
        }
        if (SkillData_Ptr(pSkill, SKILLPTR_stns))
        {
            pSkillBlock->m_pStoneBuff = NULL;
            if (pObj->IsPC())
                *(DWORD*)((BYTE*)pChar + 0x22A0) = 0;
        }
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_dmgr))
        pSkillBlock->m_pDamageReturnBuff2 = NULL;
    DWORD dwValue3C = ParamDword(SkillAction_Params(pAction), 0x3C);
    if (dwValue3C)
        pSkillBlock->UpdateFlags(dwValue3C, 0);
    if (dwReset)
        pSkillBlock->SetOverlapBits(dwReset, 1);
    const DWORD* pReal = SkillData_Ptr(pSkill, SKILLPTR_real);
    if (pReal)
    {
        pSkillBlock->UpdateStatusResist(
            pReal[0], ParamDword(SkillAction_Params(pAction), 0xC), pReal[2], pReal[1], 1);
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_hide) && !SkillData_Ptr(pSkill, SKILLPTR_trap))
    {
        pChar->SetBodyMode(0, 0xFF, 0.0f, 0);
        if (SkillData_Ptr(pSkill, SKILLPTR_GET_STSP))
        {
            pChar->m_Param.Remove(0x17, 6);
            pChar->m_Param.Remove(0x18, 6);
        }
        pSkillBlock->m_pHideBuff = NULL;
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_dtt))
        pSkillBlock->m_pAction21C = NULL;
    if (SkillData_Ptr(pSkill, SKILLPTR_dttp) && SkillAction_Params(pAction)[0x20] == 2)
        pSkillBlock->m_pAction220 = NULL;
    const DWORD* pMsch = SkillData_Ptr(pSkill, SKILLPTR_msch);
    if (pMsch)
    {
        if (*pMsch == 1 || *pMsch == 2)
            GObjPC_EndTransform((CGObjPC*)pChar);
        pSkillBlock->m_pTransformBuff = NULL;
    }
    if ((SkillData_Ptr(pSkill, SKILLPTR_ao) || SkillData_Ptr(pSkill, SKILLPTR_pw))
        && pChar->GetMotionState() == 0x0F)
    {
        pChar->SetMotionState(0, 0xFF, 0.0f);
        pSkillBlock->m_pCasting = NULL;
    }
    if (pSkillBlock->m_pCasting == pAction)
        pSkillBlock->m_pCasting = NULL;
    if (SkillData_Ptr(pSkill, SKILLPTR_pw))
    {
        pSkillBlock->m_pShieldBuff = NULL;
        pChar->SetMotionState(0, 0xFF, 0.0f);
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_hitm) && SkillAction_Params(pAction)[0x20] == 2)
        pSkillBlock->m_pAction1E8 = NULL;
    if (ParamDword(SkillAction_Params(pAction), 0x64))
        pSkillBlock->m_pAction1E0 = NULL;
    if (SkillRow(pSkill)->Basic_Activity == 1 && SkillRow(pSkill)->Param[0] == 3
        && SkillData_Ptr(pSkill, SKILLPTR_att))
    {
        pSkillBlock->m_pLinkedAction = NULL;
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_hste))
    {
        pSkillBlock->m_pSpeedBuff = NULL;
    }
    else if (SkillData_Ptr(pSkill, SKILLPTR_hst2))
    {
        // The other speed buff gets its speed back (parameters 0x17 / 0x18).
        CSkillAction* pOther = pSkillBlock->m_pSpeedBuff;
        if (pOther)
        {
            if (pOther == pAction)
            {
                pSkillBlock->m_pSpeedBuff = NULL;
            }
            else
            {
                const CSkillData* pOtherSkill = SkillAction_GetSkill(pOther);
                if (pOtherSkill)
                {
                    const DWORD* pHste = SkillData_Ptr(pOtherSkill, SKILLPTR_hste);
                    if (pHste)
                    {
                        pChar->m_Param.Set(0x17, 2, (DWORD)pOther,
                                           (float)UnsignedToDouble(*pHste));
                        pChar->m_Param.Set(
                            0x18, 2, (DWORD)pOther,
                            (float)UnsignedToDouble(
                                *SkillData_Ptr(SkillAction_GetSkill(pOther), SKILLPTR_hste)));
                    }
                    else
                    {
                        LogPrintf(0x2000001, "HST2 Changed param skill error [%d]",
                                  SkillRow(pOtherSkill)->ID);
                    }
                }
                else
                {
                    LogPrintf(0x2000001, "HST2 skill null");
                }
            }
        }
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_pola))
        GObjChar_SetModifier(FALSE, pChar, (void*)pSkill);
    CSkillAction* pCasting = pSkillBlock->m_pAction218;
    if (pCasting && SkillRow(SkillAction_GetSkill(pCasting))->ID == SkillRow(pSkill)->ID)
        pSkillBlock->m_pAction218 = NULL;
    if (pObj->IsPet() && SkillRow(pSkill)->Target_Required)
    {
        CGObjChar* pOwner = *(CGObjChar**)((BYTE*)pChar + 0x1CD8);
        if (pOwner)
            pOwner->m_Param.RemoveFromAllAndNotify((DWORD)pAction);
    }
    BYTE* pTargets = SkillAction_Targets(pAction);
    if (*(void**)(pTargets + 0x1C))
    {
        // The listener of the target block (slot 1: the end, the action).
        void** pListener = *(void***)(pTargets + 0x1C);
        typedef void (__thiscall* LISTENER_END)(void*, int, CSkillAction*);
        ((LISTENER_END)(*(void***)pListener)[1])(pListener, 1, pAction);
    }
    bool bVital = false;
    const DWORD* pChcr = SkillData_Ptr(pSkill, SKILLPTR_chcr);
    if (pChcr)
    {
        int nHP = pObj->GetCurHP();
        int nMaxHP = pObj->GetMaxHP();
        int nLimit = (int)(UnsignedToDouble(*pChcr) / 100.0 * nMaxHP);
        if (nHP > nLimit)
            pChar->SetCurHP(nLimit);
        bVital = true;
    }
    const DWORD* pCmcr = SkillData_Ptr(pSkill, SKILLPTR_cmcr);
    if (pCmcr)
    {
        int nMP = pObj->GetCurMP();
        int nMaxMP = pObj->GetMaxMP();
        int nLimit = (int)(UnsignedToDouble(*pCmcr) / 100.0 * nMaxMP);
        if (nMP > nLimit)
            pChar->SetCurMP(nLimit);
        pChar->SendVitalChange();
    }
    else if (bVital)
    {
        pChar->SendVitalChange();
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_hste) || SkillData_Ptr(pSkill, SKILLPTR_hst2))
        pChar->UpdateSpeed();
    const DWORD* pOvl2 = SkillData_Ptr(pSkill, SKILLPTR_ovl2);
    if (pOvl2 && *pOvl2)
        pSkillBlock->SetOverlapBits(*pOvl2, 1);
    return 3;
}

// sub_5857B0: event 0 checks the request and takes the costs (without casting time the hit is
// at once), event 2 the end of the casting (the projectile and its flight time, the 0xB071 hit
// to the region; afterwards 2 once the projectile arrived, else 0), event 6 a cancel; other
// events are asserted (1).
int __cdecl SkillActionHandler_Kind1(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                     int /*nZero*/)
{
    CGObj* pObj = GObj_Cast(pChar);
    CGCharSkillBlock* pSkillBlock = &pChar->m_SkillBlock;
    const CSkillData* pSkill;

    if (nEvent == 6)
    {
        pSkillBlock->SendResult(2, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
        pSkillBlock->m_pCasting = NULL;
        return 2;
    }
    if (nEvent != 0 && nEvent != 2)
    {
        BSAssertFail();
        return 1;
    }

    if (nEvent == 0)
    {
        WORD wError = CheckSkillPreEngageCondition_2_wrap(pAction, pChar, 0xFFFF);
        if (wError)
        {
            pSkillBlock->SendError(wError);
            return 2;
        }
        pSkill = SkillAction_GetSkill(pAction);
        const RefSkill* pRow = SkillRow(pSkill);
        ParamDword(SkillAction_Params(pAction), 0x10) = (WORD)pRow->Consume_HP;
        ParamDword(SkillAction_Params(pAction), 0x14) = (WORD)pRow->Consume_MP;
        SkillAction_Params(pAction)[0x18] = pRow->Consume_WHAN;
        if ((WORD)pRow->Consume_HPRatio > 0)
        {
            DWORD& dwHP = ParamDword(SkillAction_Params(pAction), 0x10);
            dwHP += pObj->GetCurHP() * (WORD)pRow->Consume_HPRatio / 100;
        }
        if ((WORD)pRow->Consume_MPRatio > 0)
        {
            DWORD& dwMP = ParamDword(SkillAction_Params(pAction), 0x14);
            dwMP += pObj->GetCurMP() * (WORD)pRow->Consume_MPRatio / 100;
        }
        if (pObj->IsPC())
        {
            DWORD& dwMP = ParamDword(SkillAction_Params(pAction), 0x14);
            dwMP = (DWORD)(__int64)(pObj->GetParam(0x8D) * (double)dwMP / 100.0);
        }
        if (pSkillBlock->m_pAction2F8 && pObj->IsPC())
        {
            double dChance = pChar->m_Param.GetValue(0xC4);
            int nRoll = rand() % 100;
            if ((double)nRoll < dChance)
            {
                DWORD& dwMP = ParamDword(SkillAction_Params(pAction), 0x14);
                double dMP = (double)dwMP;
                dwMP = (DWORD)(__int64)(dMP - pChar->m_Param.GetValue(0xC5) / 100.0
                                               * (double)dwMP);
            }
        }
        if (SkillData_Ptr(pSkill, SKILLPTR_att) && !pRow->Action_CastingTime)
        {
            const DWORD* pEfr1 = SkillData_Ptr(pSkill, SKILLPTR_efr1);
            if (pEfr1)
            {
                WORD wAttackError = SkillArea_CollectTargets(
                    pChar, SkillAction_Targets(pAction), pSkill, (const SKILL_AREA*)pEfr1, 0);
                if (wAttackError)
                {
                    pSkillBlock->SendError(wAttackError);
                    return 2;
                }
            }
            const CSkillData* pSecond =
                *(const CSkillData**)(SkillAction_Params(pAction) + 0x78);
            if (pSecond
                && (!SkillData_Ptr(pSkill, SKILLPTR_tele)
                    || !SkillData_Ptr(pSkill, SKILLPTR_tel2)
                    || !SkillData_Ptr(pSkill, SKILLPTR_tel3)))
            {
                const DWORD* pSecondEfr1 = SkillData_Ptr(pSecond, SKILLPTR_efr1);
                if (pSecondEfr1)
                {
                    WORD wAttackError = SkillArea_CollectTargets(
                        pChar, SkillAction_Targets(pAction), pSkill, (const SKILL_AREA*)pSecondEfr1,
                        1);
                    if (wAttackError)
                    {
                        pSkillBlock->SendError(wAttackError);
                        return 2;
                    }
                }
            }
            SkillAttack_HitTargets(pChar, SkillAction_Targets(pAction), SkillAction_Params(pAction));
            if (SkillData_Ptr(pSkill, SKILLPTR_cnsm) && pObj->IsPC()
                && !UseAmmunition(pChar, pSkill))
            {
                pSkillBlock->SendError(0x300E);
                return 2;
            }
        }
        *(WORD*)((BYTE*)pAction + 6) = 0x3002;
        *(DWORD*)((BYTE*)pAction + 8) = GetTickCount();
        pSkillBlock->AddAction(pAction);
        if (pObj->IsPC())
            ((CGObjPC*)pChar)->m_Block1F40.StartSkillCoolTime(pSkill);
        pSkillBlock->SendCastStart(SkillAction_Params(pAction),
                                                   *(WORD*)((BYTE*)pAction + 6),
                                                   SkillAction_Targets(pAction));
        if (!pRow->Action_CastingTime)
        {
            EngageSkill(pChar, pAction);
            pSkillBlock->m_pCasting = NULL;
            return 2;
        }
        *(DWORD*)((BYTE*)pAction + 0xC) = 0;
        pSkillBlock->m_pCasting = pAction;
    }

    // Event 2 (and an event 0 with casting time).
    pSkill = SkillAction_GetSkill(pAction);
    const RefSkill* pRow = SkillRow(pSkill);
    DWORD dwStage = *(DWORD*)((BYTE*)pAction + 0xC);
    if (dwStage)
    {
        if (dwStage == 1)
        {
            BYTE* pFlight = *(BYTE**)(SkillAction_Params(pAction) + 0x58);
            if (GetTickCount() - *(DWORD*)(pFlight + 8) > *(DWORD*)(pFlight + 0xC))
                return 2;
        }
        return 0;
    }
    if (CheckSkillPreEngageCondition_2_wrap(pAction, pChar, 0x1C))
    {
        pSkillBlock->SendResult(2, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
        pSkillBlock->m_pCasting = NULL;
        return 2;
    }
    DWORD dwCasting = pRow->Action_CastingTime;
    if (GetTickCount() - *(DWORD*)((BYTE*)pAction + 8) <= dwCasting)
        return 0;
    if ((!ParamDword(SkillAction_Params(pAction), 0x40) || dwCasting > 0)
        && CheckSkillPreEngageCondition_2_wrap(pAction, pChar, 8))
    {
        pSkillBlock->SendResult(2, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
        pSkillBlock->m_pCasting = NULL;
        return 2;
    }
    CGObj* pTarget =
        (CGObj*)Game_FindObjectByID(*(DWORD*)(SkillAction_Targets(pAction) + 0x10));
    if (!pTarget)
    {
        pSkillBlock->SendResult(2, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
        pSkillBlock->m_pCasting = NULL;
        return 2;
    }
    BYTE* pFlight = SkillFlight_New();
    if (pFlight == (BYTE*)0xCDCDCDCD)
        BSAssertFail();
    float vTo[3] = { PlaceOf(pTarget)->x, PlaceOf(pTarget)->y, PlaceOf(pTarget)->z };
    float vFrom[3] = { PlaceOf(pObj)->x, PlaceOf(pObj)->y, PlaceOf(pObj)->z };
    WORD wTargetRegion;
    WORD wCharRegion;
    const WORD* pTargetRegion = pTarget->GetRegionID(&wTargetRegion);
    const WORD* pCharRegion = pObj->GetRegionID(&wCharRegion);
    float vOffset[3];
    Region_GetOffset(vOffset, vTo, vFrom, pCharRegion, pTargetRegion);
    *(DWORD*)(pFlight + 8) = GetTickCount();
    DWORD dwSpeed = pRow->Action_FlyingSpeed;
    if (dwSpeed > 0)
    {
        *(DWORD*)(pFlight + 0xC) =
            (DWORD)(__int64)(Vec3_Length(vOffset) * 1000.0 / (double)dwSpeed);
    }
    else
    {
        *(DWORD*)(pFlight + 0xC) = 0;
    }
    *(BYTE**)(SkillAction_Params(pAction) + 0x58) = pFlight;
    *(DWORD*)((BYTE*)pAction + 0xC) = 1;

    if ((DWORD)pRow->Action_CastingTime > 0)
    {
        CMsg* pMsg = GameMsg_Alloc(0xB071);
        BYTE byOne = 1;
        pMsg->WriteBytes(&byOne, 1);
        pMsg->WriteBytes(SkillAction_Params(pAction) + 0xC, 4);
        pMsg->WriteBytes(SkillAction_Targets(pAction) + 0x14, 4);
        SkillAction_Params(pAction)[0x4C] = 0;
        if (SkillData_Ptr(pSkill, SKILLPTR_att))
        {
            const DWORD* pEfr1 = SkillData_Ptr(pSkill, SKILLPTR_efr1);
            if (pEfr1)
            {
                WORD wAttackError = SkillArea_CollectTargets(
                    pChar, SkillAction_Targets(pAction), pSkill, (const SKILL_AREA*)pEfr1, 0);
                if (wAttackError)
                {
                    pSkillBlock->SendResult(2, wAttackError,
                                          ParamDword(SkillAction_Params(pAction), 0xC), 0);
                    g_pBSNet->ReleaseMsg(pMsg);
                    pSkillBlock->m_pCasting = NULL;
                    return 2;
                }
            }
            CSkillAction* pLinked = pSkillBlock->m_pLinkedAction;
            if (pLinked)
            {
                *(const CSkillData**)(SkillAction_Params(pAction) + 0x78) =
                    SkillAction_GetSkill(pLinked);
            }
            const CSkillData* pSecond =
                *(const CSkillData**)(SkillAction_Params(pAction) + 0x78);
            if (pSecond)
            {
                const DWORD* pSecondEfr1 = SkillData_Ptr(pSecond, SKILLPTR_efr1);
                if (pSecondEfr1)
                {
                    WORD wAttackError = SkillArea_CollectTargets(
                        pChar, SkillAction_Targets(pAction), pSkill, (const SKILL_AREA*)pSecondEfr1,
                        1);
                    if (wAttackError)
                    {
                        pSkillBlock->SendResult(2, wAttackError,
                                              ParamDword(SkillAction_Params(pAction), 0xC), 0);
                        pSkillBlock->m_pCasting = NULL;
                        g_pBSNet->ReleaseMsg(pMsg);
                        return 2;
                    }
                }
            }
            SkillAttack_HitTargets(pChar, SkillAction_Targets(pAction), SkillAction_Params(pAction));
            if (SkillData_Ptr(pSkill, SKILLPTR_cnsm) && pObj->IsPC()
                && !UseAmmunition(pChar, pSkill))
            {
                pSkillBlock->SendResult(2, 0x300E,
                                      ParamDword(SkillAction_Params(pAction), 0xC), 0);
                pSkillBlock->m_pCasting = NULL;
                g_pBSNet->ReleaseMsg(pMsg);
                return 2;
            }
        }
        pMsg->WriteBytes(SkillAction_Params(pAction) + 0x4C, 1);
        if (SkillAction_Params(pAction)[0x4C] & 1)
            SkillResult_Write(*(BYTE**)(SkillAction_Params(pAction) + 0x50), pMsg);
        GObj_SendToRegion(pChar, pMsg);
    }
    if (!ParamDword(SkillAction_Params(pAction), 0x40) || (DWORD)pRow->Action_CastingTime > 0)
        EngageSkill(pChar, pAction);
    pSkillBlock->m_pCasting = NULL;
    return 0;
}

// sub_5862E0 (first in eax, action in ebx, character in edi; second, third pushed): the place a
// moving attack ends at: with pTel3 short of the first target by both BC radii, else at the
// first position of the target block; a destination farther than the range (pTel3 / pTel /
// pTel2 +4) is cut to the range. 1 and the place (+0x54 of the parameter block, flag 8 or 2 in
// +0x4C) when the move is allowed, else 0.
int SkillAction_CalcMoveDest(const DWORD* pTel, CSkillAction* pAction, CGObjChar* pChar,
                             const DWORD* pTel2, const DWORD* pTel3)
{
    CGObj* pObj = GObj_Cast(pChar);
    GOBJ_PLACE place = *PlaceOf(pObj);
    float fRange = 0.0f;
    float fOffset = 0.0f;
    GOBJ_PLACE dest;
    dest.x = 0.0f;
    dest.y = 0.0f;
    dest.z = 0.0f;
    dest.dw00 = 0;
    dest.dw04 = 0;
    dest.wRegionID = 0;
    BYTE* pTargets = SkillAction_Targets(pAction);
    if (pTel3)
    {
        SkillTargetVector& vec = TargetsOf(pTargets);
        if (vec.empty())
            return 0;
        fRange = (float)(double)pTel3[1];
        SkillAction_Params(pAction)[0x4C] |= 8;
        CGObj* pTarget = (CGObj*)Game_FindObjectByID(TargetsOf(SkillAction_Targets(pAction))[0].dwGameID);
        if (!pTarget || !pTarget->IsChar())
            return 0;
        GOBJ_PLACE target = *PlaceOf(pTarget);
        dest.wRegionID = target.wRegionID;
        dest.x = target.x;
        dest.y = target.y;
        dest.z = target.z;
        int nRadius = pChar->GetBCRadius();
        nRadius += ((CGObjChar*)pTarget)->GetBCRadius();
        fOffset = (float)nRadius;
    }
    else
    {
        std::vector<SKILL_TARGET_POS>& vecPos =
            *(std::vector<SKILL_TARGET_POS>*)(pTargets + 0x4C);
        if (vecPos.empty())
            return 0;
        if (pTel)
        {
            fRange = (float)(double)pTel[1];
            SkillAction_Params(pAction)[0x4C] |= 8;
        }
        else if (pTel2)
        {
            fRange = (float)(double)pTel2[1];
            SkillAction_Params(pAction)[0x4C] |= 2;
        }
        const SKILL_TARGET_POS& pos =
            (*(std::vector<SKILL_TARGET_POS>*)(SkillAction_Targets(pAction) + 0x4C))[0];
        dest.wRegionID = pos.wRegionID;
        dest.x = (float)pos.nX;
        dest.y = (float)pos.nY;
        dest.z = (float)pos.nZ;
    }

    WORD wDestRegion = dest.wRegionID;
    float vFrom[3] = { place.x, place.y, place.z };
    WORD wCharRegion;
    const WORD* pCharRegion = pObj->GetRegionID(&wCharRegion);
    float vOffset[3];
    Region_GetOffset(vOffset, &dest.x, vFrom, pCharRegion, &wDestRegion);
    float fSquare = vOffset[0] * vOffset[0] + vOffset[1] * vOffset[1] + vOffset[2] * vOffset[2];
    if (fRange < sqrt(fSquare))
    {
        Vec3_Normalize(vOffset);
        dest.wRegionID = place.wRegionID;
        vOffset[0] *= fRange;
        vOffset[1] *= fRange;
        vOffset[2] *= fRange;
        dest.x = place.x + vOffset[0];
        dest.y = place.y + vOffset[1];
        dest.z = vOffset[2] + place.z;
        Region_Normalize(&dest.x, &dest.wRegionID);
    }
    else if (pTel3)
    {
        Vec3_Normalize(vOffset);
        vOffset[0] *= fOffset;
        vOffset[1] = (float)(0.0 * fOffset);
        vOffset[2] *= fOffset;
        dest.x -= vOffset[0];
        dest.y -= vOffset[1];
        dest.z -= vOffset[2];
    }

    // The move is checked from the region of the character's place on (its +8; the original
    // passes the address of the region field of both places).
    pChar->m_SkillBlock.m_dw1D4 = 1;
    int nPCorCOS = (pObj->IsPC() || pObj->IsCOS()) ? 1 : 0;
    DWORD dwResult = g_pRegionManager->ResolveMove(nPCorCOS, 1,
                                                   (GOBJ_PLACE*)&place.wRegionID,
                                                   (GOBJ_PLACE*)&dest.wRegionID, 0, pObj);
    if (dwResult & 0x10000000)
    {
        pChar->m_SkillBlock.m_dw1D4 = 0;
        return 0;
    }
    BYTE* pPlace = SkillPlace_New();
    *(BYTE**)(SkillAction_Params(pAction) + 0x54) = pPlace;
    *(WORD*)(pPlace + 6) = dest.wRegionID;
    *(int*)(pPlace + 8) = (int)dest.x;
    *(int*)(pPlace + 0xC) = (int)dest.y;
    *(int*)(pPlace + 0x10) = (int)dest.z;
    return 1;
}

// CheckSkillPreEngageCondition (0x586700): event 0 checks the request and takes the costs (an
// attack without casting time hits at once), event 2 the end of the casting (the hit and the
// 0xB071 result to the region), event 6 a cancel; 4 for other events.
int __cdecl CheckSkillPreEngageCondition(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                         int /*nZero*/)
{
    CGObj* pObj = GObj_Cast(pChar);
    CGCharSkillBlock* pSkillBlock = &pChar->m_SkillBlock;
    const CSkillData* pSkill;

    if (nEvent == 6)
    {
        pSkillBlock->SendResult(2, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
        pSkillBlock->m_pCasting = NULL;
        return 2;
    }
    if (nEvent != 0 && nEvent != 2)
        return 4;

    if (nEvent == 0)
    {
        WORD wError = CheckSkillPreEngageCondition_2_wrap(pAction, pChar, 0xFFFF);
        if (wError)
        {
            if (g_bLogDeadSkill)
                LogPrintf(0x3000000, "CheckSkillPreEngageCondition() FALSE [Result:%d]", wError);
            pSkillBlock->SendError(wError);
            return 2;
        }
        pSkill = SkillAction_GetSkill(pAction);
        const RefSkill* pRow = SkillRow(pSkill);
        ParamDword(SkillAction_Params(pAction), 0x10) = (WORD)pRow->Consume_HP;
        ParamDword(SkillAction_Params(pAction), 0x14) = (WORD)pRow->Consume_MP;
        SkillAction_Params(pAction)[0x18] = pRow->Consume_WHAN;
        if ((WORD)pRow->Consume_HPRatio > 0)
        {
            DWORD& dwHP = ParamDword(SkillAction_Params(pAction), 0x10);
            dwHP += pObj->GetCurHP() * (WORD)pRow->Consume_HPRatio / 100;
        }
        if ((WORD)pRow->Consume_MPRatio > 0)
        {
            DWORD& dwMP = ParamDword(SkillAction_Params(pAction), 0x14);
            dwMP += pObj->GetCurMP() * (WORD)pRow->Consume_MPRatio / 100;
        }
        if (pObj->IsPC())
        {
            DWORD& dwMP = ParamDword(SkillAction_Params(pAction), 0x14);
            dwMP = (DWORD)(__int64)(pObj->GetParam(0x8D) / 100.0 * (double)dwMP);
        }
        static const int s_anMPReduce[] = { SKILLPTR_GET_WIMD, SKILLPTR_GET_BDMD,
                                            SKILLPTR_GET_HLMD };
        for (int i = 0; i < 3; ++i)
        {
            const DWORD* pID = SkillData_Ptr(pSkill, s_anMPReduce[i]);
            if (!pID)
                continue;
            const DWORD* pParam = pSkillBlock->FindParam(*pID);
            if (!pParam)
                continue;
            DWORD& dwMP = ParamDword(SkillAction_Params(pAction), 0x14);
            dwMP = (DWORD)(__int64)((1.0 - (double)pParam[1] / 100.0) * (double)dwMP);
        }
        if (pSkillBlock->m_pAction2F8 && pObj->IsPC())
        {
            double dChance = pChar->m_Param.GetValue(0xC4);
            int nRoll = rand() % 100;
            if ((double)nRoll < dChance)
            {
                DWORD& dwMP = ParamDword(SkillAction_Params(pAction), 0x14);
                double dMP = (double)dwMP;
                dwMP = (DWORD)(__int64)(dMP - pChar->m_Param.GetValue(0xC5) / 100.0
                                               * (double)dwMP);
            }
        }
        if (!pRow->Action_CastingTime)
        {
            const DWORD* pEfr1 = SkillData_Ptr(pSkill, SKILLPTR_efr1);
            if (pEfr1
                && SkillArea_CollectTargets(pChar, SkillAction_Targets(pAction), pSkill,
                                            (const SKILL_AREA*)pEfr1, 0))
            {
                return 2;
            }
            const CSkillData* pSecond =
                *(const CSkillData**)(SkillAction_Params(pAction) + 0x78);
            if (pSecond
                && (!SkillData_Ptr(pSkill, SKILLPTR_tele)
                    || !SkillData_Ptr(pSkill, SKILLPTR_tel2)
                    || !SkillData_Ptr(pSkill, SKILLPTR_tel3)))
            {
                const DWORD* pSecondEfr1 = SkillData_Ptr(pSecond, SKILLPTR_efr1);
                if (pSecondEfr1)
                {
                    WORD wAttackError = SkillArea_CollectTargets(
                        pChar, SkillAction_Targets(pAction), pSkill, (const SKILL_AREA*)pSecondEfr1,
                        1);
                    if (wAttackError)
                    {
                        pSkillBlock->SendError(wAttackError);
                        return 2;
                    }
                }
            }
            SkillAttack_HitTargets(pChar, SkillAction_Targets(pAction), SkillAction_Params(pAction));
            const DWORD* p2EC = SkillData_Ptr(pSkill, SKILLPTR_tele);
            if ((p2EC || SkillData_Ptr(pSkill, SKILLPTR_tel2)
                 || SkillData_Ptr(pSkill, SKILLPTR_tel3))
                && !SkillAction_CalcMoveDest(p2EC, pAction, pChar,
                                             SkillData_Ptr(pSkill, SKILLPTR_tel2),
                                             SkillData_Ptr(pSkill, SKILLPTR_tel3)))
            {
                return 2;
            }
        }
        *(WORD*)((BYTE*)pAction + 6) = 0x3002;
        *(DWORD*)((BYTE*)pAction + 8) = GetTickCount();
        pSkillBlock->AddAction(pAction);
        if (pRow->Action_ReuseDelay && pObj->IsPC())
            ((CGObjPC*)pChar)->m_Block1F40.StartSkillCoolTime(pSkill);
        pSkillBlock->SendCastStart(SkillAction_Params(pAction),
                                                   *(WORD*)((BYTE*)pAction + 6),
                                                   SkillAction_Targets(pAction));
        if (!pRow->Action_CastingTime)
        {
            EngageSkill(pChar, pAction);
            pSkillBlock->m_pCasting = NULL;
            return 2;
        }
        *(DWORD*)((BYTE*)pAction + 0xC) = 0;
        pSkillBlock->m_pCasting = pAction;
    }

    // Event 2 (and an event 0 with casting time): the end of the casting.
    pSkill = SkillAction_GetSkill(pAction);
    if ((DWORD)SkillRow(pSkill)->Action_CastingTime > 0)
    {
        if (!*(DWORD*)((BYTE*)pAction + 0x10)
            || CheckSkillPreEngageCondition_2_wrap(pAction, pChar, 0x1C))
        {
            pSkillBlock->SendResult(2, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
            pSkillBlock->m_pCasting = NULL;
            return 2;
        }
    }
    std::vector<DWORD> vecLocal;    // constructed and destroyed only
    pSkill = SkillAction_GetSkill(pAction);
    const RefSkill* pRow = SkillRow(pSkill);
    if (pRow->Action_CastingTime
        && GetTickCount() - *(DWORD*)((BYTE*)pAction + 8) <= (DWORD)pRow->Action_CastingTime)
    {
        return 0;
    }
    if ((DWORD)pRow->Action_CastingTime > 0)
    {
        if (CheckSkillPreEngageCondition_2_wrap(pAction, pChar, 8))
        {
            pSkillBlock->SendResult(2, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
            pSkillBlock->m_pCasting = NULL;
            return 2;
        }
        CMsg* pMsg = GameMsg_Alloc(0xB071);
        BYTE byOne = 1;
        pMsg->WriteBytes(&byOne, 1);
        pMsg->WriteBytes(SkillAction_Params(pAction) + 0xC, 4);
        SkillAction_Params(pAction)[0x4C] = 0;
        const DWORD* pEfr1 = SkillData_Ptr(pSkill, SKILLPTR_efr1);
        if (pEfr1
            && SkillArea_CollectTargets(pChar, SkillAction_Targets(pAction), pSkill,
                                        (const SKILL_AREA*)pEfr1, 0))
        {
            pSkillBlock->m_pCasting = NULL;
            g_pBSNet->ReleaseMsg(pMsg);
            return 2;
        }
        CSkillAction* pLinked = pSkillBlock->m_pLinkedAction;
        if (pLinked)
        {
            *(const CSkillData**)(SkillAction_Params(pAction) + 0x78) =
                SkillAction_GetSkill(pLinked);
        }
        const CSkillData* pSecond = *(const CSkillData**)(SkillAction_Params(pAction) + 0x78);
        if (pSecond)
        {
            const DWORD* pAreaEfr = SkillData_Ptr(pSkill, SKILLPTR_efr1);
            const DWORD* pAtt = SkillData_Ptr(pSkill, SKILLPTR_att);
            if (pAtt && pAtt[4])
                pAreaEfr = SkillData_Ptr(pSecond, SKILLPTR_efr1);
            if (pAreaEfr && SkillData_589D20(pSkill))
            {
                WORD wAttackError = SkillArea_CollectTargets(
                    pChar, SkillAction_Targets(pAction), pSkill, (const SKILL_AREA*)pAreaEfr, 1);
                if (wAttackError)
                {
                    pSkillBlock->SendResult(2, wAttackError,
                                          ParamDword(SkillAction_Params(pAction), 0xC), 0);
                    pSkillBlock->m_pCasting = NULL;
                    g_pBSNet->ReleaseMsg(pMsg);
                    return 2;
                }
            }
        }
        SkillAttack_HitTargets(pChar, SkillAction_Targets(pAction), SkillAction_Params(pAction));
        if (pObj->IsPC())
        {
            SkillTargetVector& vec = TargetsOf(SkillAction_Targets(pAction));
            for (SkillTargetVector::iterator it = vec.begin(); it != vec.end(); ++it)
            {
                // BUG(GS-1194): a target that left the game is not checked.
                CGObj* pTarget = (CGObj*)Game_FindObjectByID(it->dwGameID);
                if (pTarget->IsPC() && pObj->IsPC() && !SkillData_589D20(pSkill))
                    GObjPC_OnAttackPC((CGObjPC*)pChar, (CGObjChar*)pTarget, 0);
            }
        }
        const DWORD* p2EC = SkillData_Ptr(pSkill, SKILLPTR_tele);
        if ((p2EC || SkillData_Ptr(pSkill, SKILLPTR_tel2)
             || SkillData_Ptr(pSkill, SKILLPTR_tel3))
            && !SkillAction_CalcMoveDest(p2EC, pAction, pChar,
                                         SkillData_Ptr(pSkill, SKILLPTR_tel2),
                                         SkillData_Ptr(pSkill, SKILLPTR_tel3)))
        {
            g_pBSNet->ReleaseMsg(pMsg);
            return 2;
        }
        pMsg->WriteBytes(SkillAction_Targets(pAction) + 0x14, 4);
        pMsg->WriteBytes(SkillAction_Params(pAction) + 0x4C, 1);
        if (SkillAction_Params(pAction)[0x4C] & 1)
            SkillResult_Write(*(BYTE**)(SkillAction_Params(pAction) + 0x50), pMsg);
        if (SkillAction_Params(pAction)[0x4C] & 0xA)
            SkillPlace_Write(*(BYTE**)(SkillAction_Params(pAction) + 0x54), pMsg);
        GObj_SendToRegion(pChar, pMsg);
    }
    else
    {
        pSkillBlock->SendResult(1, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
    }
    if (!ParamDword(SkillAction_Params(pAction), 0x40) || (DWORD)pRow->Action_CastingTime > 0)
        EngageSkill(pChar, pAction);
    pSkillBlock->m_pCasting = NULL;
    return 2;
}

// sub_587260
int __cdecl SkillActionHandler_Kind4(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                     int /*nZero*/)
{
    switch (nEvent)
    {
    case 3:
        EngageSkill(pChar, pAction);
        pChar->m_SkillBlock.AddAction(pAction);
        return 0;
    case 4:
    case 5:
        return 1;
    case 6:
        SkillAction_587210(pAction, pChar);
        return 0;
    default:
        BSAssertFail();
        return 1;
    }
}

// sub_587210 (action in ecx, character in edx): eax is the skill when it has no 'real'.
INT_PTR SkillAction_587210(CSkillAction* pAction, CGObjChar* pChar)
{
    const CSkillData* pSkill = SkillAction_GetSkill(pAction);
    if (SkillData_Ptr(pSkill, 0x418))
        *(DWORD*)((BYTE*)pChar + 0xC34) = 0;
    const DWORD* pReal = SkillData_Ptr(pSkill, 0x300);
    if (pReal)
    {
        return pChar->m_SkillBlock.UpdateStatusResist(
            pReal[0], *(DWORD*)(SkillAction_Params(pAction) + 0xC), pReal[2], pReal[1], 1);
    }
    return (INT_PTR)pSkill;
}

// sub_5872C0 (manager in eax)
CGObjRelation* GObjRelationMgr_NewRelation(CGObjRelationMgr* pMgr)
{
    CGObjRelation* pRelation = CGObjRelation::Create();
    if (!pRelation)
    {
        BSAssertFail();
        return pRelation;
    }
    pRelation->SetOwner(pMgr->m_pOwner);
    pRelation->m_dw10 = 1;
    pMgr->m_set2C.insert(pRelation);
    return pRelation;
}

// sub_5826B0 (manager in eax, relation pushed)
void GObjRelationMgr_ReleaseRelation(CGObjRelationMgr* pMgr, CGObjRelation* pRelation)
{
    if (pRelation->m_dw10 != 1)
    {
        pRelation->Detach(0);
        return;
    }
    ObjObserverSet::iterator it = pMgr->m_set2C.find(pRelation);
    if (it == pMgr->m_set2C.end())
    {
        BSAssertFail();
        return;
    }
    pRelation->Detach(0);
    CGObjRelation::Destroy(&pRelation);
    pMgr->m_set2C.erase(it);
}

// sub_5875D0 (owner in eax, key pushed): the value of the key in the map +4 of the owner, NULL
// without one.
void* SkillOwnerMap_Find(BYTE* pOwner, DWORD dwKey)
{
    std::map<DWORD, void*>& map = *(std::map<DWORD, void*>*)(pOwner + 4);
    std::map<DWORD, void*>::iterator it = map.find(dwKey);
    if (it == map.end())
        return NULL;
    return it->second;
}

// sub_5855F0 (hit in eax, message in esi)
CMsg* SkillResultHit_Write(const BYTE* pHit, CMsg* pMsg)
{
    pMsg->WriteBytes(pHit + 5, 1);
    BYTE byKind = pHit[5] & 0x7F;
    if (byKind == 7)
    {
        DWORD dwValue = pHit[6] | (*(const DWORD*)(pHit + 0x20) << 8);
        pMsg->WriteBytes(&dwValue, 4);
        pMsg->WriteBytes(pHit + 0x1A, 2);
        pMsg->WriteBytes(pHit + 0x1C, 2);
        return pMsg;
    }
    if (!byKind || byKind == 5 || byKind == 4)
    {
        DWORD dwValue = pHit[6] | (*(const DWORD*)(pHit + 0x20) << 8);
        pMsg->WriteBytes(&dwValue, 4);
        pMsg->WriteBytes(pHit + 8, 4);
        if (byKind == 4)
        {
            pMsg->WriteBytes(pHit + 0xC, 2);
            pMsg->WriteBytes(pHit + 0xE, 0xC);
            return pMsg;
        }
    }
    if (byKind == 5)
    {
        pMsg->WriteBytes(pHit + 0xC, 2);
        pMsg->WriteBytes(pHit + 0xE, 0xC);
    }
    return pMsg;
}

// sub_5856D0 (target in eax, message in ecx)
CMsg* SkillResultTarget_Write(BYTE* pTarget, CMsg* pMsg)
{
    pMsg->WriteBytes(pTarget + 8, 4);
    SkillResultList& lst = *(SkillResultList*)(pTarget + 0x58);
    for (SkillResultList::iterator it = lst.begin(); it != lst.end(); ++it)
        SkillResultHit_Write(*it, pMsg);
    return pMsg;
}

// sub_585730 (result in eax, message in ebx)
CMsg* SkillResult_Write(BYTE* pResult, CMsg* pMsg)
{
    SkillResultList& lst = *(SkillResultList*)(pResult + 8);
    BYTE byCount = (BYTE)lst.size();
    pMsg->WriteBytes(pResult + 5, 1);
    pMsg->WriteBytes(&byCount, 1);
    for (SkillResultList::iterator it = lst.begin(); it != lst.end(); ++it)
        SkillResultTarget_Write(*it, pMsg);
    return pMsg;
}

// sub_5862B0 (place in eax, message in esi): the region (+6) and the position (+8, 12 bytes).
CMsg* SkillPlace_Write(const BYTE* pPlace, CMsg* pMsg)
{
    pMsg->WriteBytes(pPlace + 6, 2);
    pMsg->WriteBytes(pPlace + 8, 0xC);
    return pMsg;
}

DWORD g_nSkillParamCount = 1;

DWORD g_dwSkillActionKind = 0;

DWORD g_adwBasicAttackSkillID[32];

DWORD g_dwChFortressWeaponSkillID = 0;

DWORD g_dwEuFortressWeaponSkillID = 0;

DWORD g_dwAutoMobRefObjID = 0;

std::list<CSkillData*> g_listHarmonySkill;

SKILL_ACTION_ID_POOL g_SkillActionIDPool;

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
