#pragma once

#include <winsock2.h>
#include <windows.h>

#include "GameServer/GObj.h"
#include "GameServer/GParamKeeper.h"

// GCharAbnormalStatusMgr.cpp: the abnormal states (frozen, burnt, poisoned, stunned ...) of a
// character: 32 status slots, one handler per slot for the start, the tick and the end of the
// state, the update of the character's timer and the client data.

class CGObjChar;
class CMsg;

// ---------------------------------------------------------------------------------------------
// Provided by GS65: Skill::sAbnormalStatus (vftable slot 0 0x5AA1C0, the release to its pool;
// 0x60 bytes), the description of one abnormal state, and the mask table 0xC63EC8 (one bit per
// status index: indexes 6, 7 and 14 are 0x40, 0x80 and 0x4000 in sub_4A4390).

namespace Skill
{

struct sAbnormalStatus
{
    sAbnormalStatus()
        : byInUse(0), w54(0)
    {
    }
    // sub_50FDA0 (target in eax, source in ecx): the copy leaves by07, by19, w26, w32 and w56
    // out.
    sAbnormalStatus(const sAbnormalStatus& other)
        : byInUse(other.byInUse), byIndex(other.byIndex), byKind(other.byKind),
          dwMask(other.dwMask), dwDuration(other.dwDuration), dwInterval(other.dwInterval),
          dw14(other.dw14), byLevel(other.byLevel), wLevel2(other.wLevel2), dw1C(other.dw1C),
          f20(other.f20), w24(other.w24), dw28(other.dw28), dw2C(other.dw2C), w30(other.w30),
          dw34(other.dw34), dw38(other.dw38), dw3C(other.dw3C), dw40(other.dw40),
          dw44(other.dw44), dw48(other.dw48), dwCasterID(other.dwCasterID), dw50(other.dw50),
          w54(other.w54), dw58(other.dw58), dwPvPValue(other.dwPvPValue)
    {
    }
    // Skill::sAbnormalStatus::vf00 (0x5AA1C0): back to the pool (+4 cleared), or logged.
    virtual void Release();                                                         // 0

    BYTE            byInUse;        // +04
    BYTE            byIndex;        // +05 the status index (0 .. 31)
    BYTE            byKind;         // +06 1: mask & 0x3F, 2: mask & 0x17FEFC0, else 0
    BYTE            by07;           // +07
    DWORD           dwMask;         // +08 g_adwAbnormalStatusMask[byIndex]
    DWORD           dwDuration;     // +0C ms
    DWORD           dwInterval;     // +10 ms between two ticks (status 11)
    DWORD           dw14;           // +14
    BYTE            byLevel;        // +18
    BYTE            by19;           // +19
    WORD            wLevel2;        // +1A compared before the level when it is set
    DWORD           dw1C;           // +1C
    float           f20;            // +20
    WORD            w24;            // +24
    WORD            w26;            // +26
    DWORD           dw28;           // +28
    DWORD           dw2C;           // +2C
    WORD            w30;            // +30
    WORD            w32;            // +32
    DWORD           dw34;           // +34
    DWORD           dw38;           // +38
    DWORD           dw3C;           // +3C
    DWORD           dw40;           // +40
    DWORD           dw44;           // +44
    DWORD           dw48;           // +48
    DWORD           dwCasterID;     // +4C the game ID of the character that caused it
    DWORD           dw50;           // +50
    WORD            w54;            // +54
    WORD            w56;            // +56
    DWORD           dw58;           // +58
    DWORD           dwPvPValue;     // +5C
};

C_ASSERT(FIELD_OFFSET(sAbnormalStatus, byIndex) == 0x05);
C_ASSERT(FIELD_OFFSET(sAbnormalStatus, dwCasterID) == 0x4C);
C_ASSERT(sizeof(sAbnormalStatus) == 0x60);

}

// sub_5AA450 (status in eax, index in cl): index, mask and kind of the slot.
void AbnormalStatus_SetIndex(Skill::sAbnormalStatus* pStatus, BYTE byIndex);
extern const DWORD g_adwAbnormalStatusMask[32];                                    // 0xC63EC8

// ---------------------------------------------------------------------------------------------
// One status slot of a character (vftable 0xAEBE1C, slot 0 inherited): the state, its timers.

struct sGCharAbnormalStatus : public Skill::sAbnormalStatus
{
    sGCharAbnormalStatus() {}
    // sGCharAbnormalStatus::ctor (0x50FD60, source in edi, target in esi): the base copy, then
    // the fields (by63 and the padding stay out).
    sGCharAbnormalStatus(const sGCharAbnormalStatus& other)
        : Skill::sAbnormalStatus(other), byActive(other.byActive), byCured(other.byCured),
          byRefreshed(other.byRefreshed), dwStartTick(other.dwStartTick),
          dwLastTick(other.dwLastTick), byCasterLost(other.byCasterLost)
    {
    }

    BYTE            byActive;       // +60
    BYTE            byCured;        // +61 ended by a cure (1) instead of by time (0)
    BYTE            byRefreshed;    // +62 replaced by a stronger one while active
    BYTE            by63;           // +63
    DWORD           dwStartTick;    // +64
    DWORD           dwLastTick;     // +68
    BYTE            byCasterLost;   // +6C the caster died or left (no kill credit)
    BYTE            pad6D[3];       // +6D
};

C_ASSERT(FIELD_OFFSET(sGCharAbnormalStatus, byActive) == 0x60);
C_ASSERT(FIELD_OFFSET(sGCharAbnormalStatus, byCasterLost) == 0x6C);
C_ASSERT(sizeof(sGCharAbnormalStatus) == 0x70);

// The arguments of CureStatus (sub_4A56C0).
struct ABNORMAL_CURE_COST
{
    DWORD           dwMask;         // +0 the statuses
    WORD            wCount;         // +4 passed to CFormulae::GetCountCost
};
struct ABNORMAL_CURE_CHANCE
{
    DWORD           dwMask;         // +0 the statuses
    int             nProb;          // +4 divided by the level difference
    DWORD           dwLevel;        // +8
};

// ---------------------------------------------------------------------------------------------
// The abnormal state manager of a character (0xE90 bytes).

class __single_inheritance CGCharAbnormalStatusMgr;

class CGCharAbnormalStatusMgr
{
public:
    enum
    {
        STATUS_COUNT = 32,

        EVENT_START = 0,
        EVENT_TICK = 1,
        EVENT_END = 2,
    };

    typedef void (CGCharAbnormalStatusMgr::*PFN_HANDLER)(BYTE byEvent,
                                                         sGCharAbnormalStatus* pStatus);

    // sub_4A40C0 (manager in eax): the slots, the handlers; slots 12, 23 and 25 .. 31 get none.
    CGCharAbnormalStatusMgr();
    // sub_4A41E0 (CGObjChar::dtor, GS25): Reset.
    ~CGCharAbnormalStatusMgr()
    {
        Reset();
    }

    // sub_4A41F0 (manager in edi, __stdcall; CGObjChar::vf212): the slot indexes and the owner.
    void Init(CGObjChar* pOwner);
    // sub_4A4230 (manager in eax; CGObjChar::vf214, thunk sub_4A41E0): everything off.
    void Reset();
    // sub_4A4270 (status in eax, manager in ebx; sub_593ED0): a new state from pStatus; FALSE
    // for a non-living owner, a weaker state than the active one or an unknown caster.
    BOOL AddStatus(const Skill::sAbnormalStatus* pStatus);
    // sub_4A4390 (manager in esi; sub_4A9900): ticks, ends what timed out, sends the change.
    void Update();
    // sub_4A5660 (index in dl, manager in esi; sub_58E5F0, sub_593800): ends one state.
    void RemoveStatus(BYTE byIndex);
    // sub_4A56C0 (__stdcall; CGItemExpendable::vf308 / vf327, sub_593F50): cures the active
    // states the arguments select (pdwMaxCount: that many, in random order).
    void CureStatus(const DWORD* pdwCostByIndex, const ABNORMAL_CURE_COST* pCost,
                    const ABNORMAL_CURE_CHANCE* pChance, const DWORD* pdwMaxCount);
    // sub_4A59F0 (__stdcall; sub_4A4390, sub_4DF290): ends every state.
    void ClearAll();
    // sub_4A5A50 (__stdcall; CGObjPC / CGObjNPC / CGObjCOS_GoldPet slot 310): the mask and the
    // levels of the states of kind 2.
    void WriteVitalInfo(CMsg* pMsg);

    // sub_4A5C60 (GS25): the 0x30D2 message of the states to the owner.
    void SendUpdate();
    // CGObjPC::SetField_0xE8C (0x4A5E10, GS25; manager in eax, value in cl)
    void SetClearPending(BYTE byValue)
    {
        m_byClearPending = byValue;
    }

private:
    // The deactivation the ends of a state share: the flags, then the end handler.
    void EndStatus(sGCharAbnormalStatus* pStatus, BYTE byCured);
    // The mask of the active states.
    DWORD CalcActiveMask() const;

    void OnStatus00(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A4570
    void OnStatus01(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A45D0
    void OnStatus02(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A46F0
    void OnStatus03(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A4850
    void OnStatus04(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A4940
    void OnStatus05(BYTE byEvent, sGCharAbnormalStatus* pStatus) {} // nullsub_2
    void OnStatus06(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A49F0
    void OnStatus07(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A4A50
    void OnStatus08(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A4A90
    void OnStatus09(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A4BD0
    void OnStatus10(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A4C60
    void OnStatus11(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A4CC0
    void OnStatus13(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A4E20
    void OnStatus14(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A4EC0
    void OnStatus15(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A4F20
    void OnStatus16(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A4F70
    void OnStatus17(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A5160
    void OnStatus18(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A5240
    void OnStatus19(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A5000
    void OnStatus20(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A50B0
    void OnStatus21(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A5320
    void OnStatus22(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A54A0
    void OnStatus24(BYTE byEvent, sGCharAbnormalStatus* pStatus);  // sub_4A5620

    // The shared bodies of 09 / 16, 17 / 18 and 21 / 22.
    void OnMonsterEvent(BYTE byEvent, sGCharAbnormalStatus* pStatus, int nKind);
    void OnReduceParam(BYTE byEvent, sGCharAbnormalStatus* pStatus, WORD wParam);
    void OnDrain(BYTE byEvent, sGCharAbnormalStatus* pStatus, WORD wRateParam,
                 WORD wValueParam, BOOL bMP);
    // The damage of the tick handlers 02 / 04 / 11: the caster (none when it is lost) and the
    // owner's slot 319.
    CGObjChar* FindTickCaster(sGCharAbnormalStatus* pStatus);

public:
    CGObjChar*              m_pOwner;               // +000
    DWORD                   m_dwMask;               // +004 the active states
    BYTE                    m_bySpeedState;         // +008 32 at the start, 1 / 8 by 01 / 08
    BYTE                    m_pad09[3];             // +009
    sGCharAbnormalStatus    m_aStatus[STATUS_COUNT]; // +00C
    PFN_HANDLER             m_apfnHandler[STATUS_COUNT]; // +E0C
    BYTE                    m_byClearPending;       // +E8C Update ends every state
    BYTE                    m_padE8D[3];            // +E8D
};

C_ASSERT(sizeof(CGCharAbnormalStatusMgr::PFN_HANDLER) == 4);
C_ASSERT(FIELD_OFFSET(CGCharAbnormalStatusMgr, m_aStatus) == 0x0C);
C_ASSERT(FIELD_OFFSET(CGCharAbnormalStatusMgr, m_apfnHandler) == 0xE0C);
C_ASSERT(FIELD_OFFSET(CGCharAbnormalStatusMgr, m_byClearPending) == 0xE8C);
C_ASSERT(sizeof(CGCharAbnormalStatusMgr) == 0xE90);

// ---------------------------------------------------------------------------------------------
// The parameter block of a character (+0x1EC, CParamKeeper): sub_4B3510 ParamKeeper_SetEntry
// (the key is the source: 5 or 0 here) and sub_4B3570 ParamBlock_Remove, GParamKeeper.h.

// ---------------------------------------------------------------------------------------------
// Provided by GS34 .. GS37 / GS64 (CGObjChar, CGObjPC, the skill part): the calls of the
// manager into its owner. Virtual slots in the comments. Slots 314 / 334: GParamKeeper.h.

void GObjChar_Slot300(CGObjChar* pChar, float f, int n);                     // +0x4B0
BOOL GObjChar_Slot304(CGObjChar* pChar);                                     // +0x4C0
void GObjChar_SendParam140(CGObjChar* pChar);                                // +0x4EC
// +0x4FC: the damage of a state (attacker, amount twice, 2, the status).
void GObjChar_TakeDamage(CGObjChar* pChar, CGObjChar* pAttacker, int nDamage, int nDamage2,
                      int nKind, sGCharAbnormalStatus* pStatus);
void GObjChar_StopActions(CGObjChar* pChar, BYTE byValue);                   // +0x570
// The object at +0x188 of a character and its slot 7 (+0x1C; monsters only here).
void GObjChar_CmdSourceOnEvent(CGObjChar* pChar, int nEvent, int nStatus, DWORD dwCasterID);
// +0x2038 of a player (tested 0 before the PvP check): the size of CGObjPC::m_map2030.
// +0xA0C of a character: set to the refresh flag when the states change.
inline BYTE& GObjChar_SendAbnormalFlag(CGObjChar* pChar)
{
    return *((BYTE*)pChar + 0xA0C);
}
// +0xA30 of a character, the skill state block (sub_5A1A20, sub_59B300): GObjChar_GetSkillBlock,
// GSkillObject.h.

// sub_5A1A20 (chance in eax, block in edx, flags in ecx): TRUE when the roll succeeds.
BOOL SkillBlock_Roll(int nChance, void* pBlock, DWORD dwFlags);
// sub_59B300 (status in eax, block in ebx): the end of status 24 for a living character.
void SkillBlock_OnStatus24End(sGCharAbnormalStatus* pStatus, void* pBlock);
// sub_4E6590 (caster in eax, owner in ecx): the PvP value of a state between two players.
DWORD GObjPC_GetAbnormalPvPValue(CGObjChar* pCaster, CGObjChar* pOwner);
// sub_4EB320 (owner in edi, caster in esi): the PvP check of a damage tick.
BOOL GObjPC_CanDamageByAbnormal(CGObjChar* pOwner, CGObjChar* pCaster, BYTE byValue);
