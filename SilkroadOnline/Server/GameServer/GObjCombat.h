#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjChar;
class CSiegeFortressMgr;

// GObjCombat.cpp / GObjPC_Combat.cpp: the death, damage, enemy and attack check slots of the
// characters (306 / 307, 317 / 318, 356 / 357, 394 .. 396; 0x528CF0 .. 0x52DAD0). Slot 306 /
// 317 / 356 / 394 are the default rules, 307 / 318 / 357 / 395 the rules of a siege world and
// 396 the rules of a battle arena; the world context controller (slots 3, 5, 9, 10) picks one.
//
// The error codes of the attack checks (WORD out):
//   0x3006 not attackable, 0x3009 no target / region, 0x3010 out of sight (arena),
//   0x3014 / 0x3015 the daily PK count / the PK penalty points, 0x3016 / 0x3017 the level of
//   the attacker / the target below 20, 0x3018 not a PK region, 0x3019 job PvP, 0x3020 a safe
//   body mode or one free battle team, 0x3022 a party member, 0x3024 a hunter against a weak
//   trader, 0x3025 a teenage server, 0x3027 the job state 4 does not match; the siege checks
//   0x303C the own guild / alliance, 0x303E / 0x303F the own structure, 0x3040 / 0x3046 the
//   gate, 0x3041 no siege running, 0x3042 refused / out of sight, 0x3043 not now, 0x3044 a
//   structure of level 0, 0x3045 a structure for a COS.

// ---------------------------------------------------------------------------------------------
// Provided by GS85 / GS86 (CSiegeFortressMgr, 0xD6A9EC), the fortress ID in eax unless noted.

// sub_634F60 (the manager and the RefEventStructID pushed): a structure of type 6 is destroyed.
void SiegeFortressMgr_Sub634F60(DWORD dwFortressID, CSiegeFortressMgr* pMgr,
                                DWORD dwRefEventStructID);
// sub_634FD0 (all pushed): a structure of type 5 is destroyed.
void SiegeFortressMgr_Sub634FD0(CSiegeFortressMgr* pMgr, DWORD dwFortressID,
                                DWORD dwRefEventStructID);
// sub_6352C0 (attacker in ecx, damage in ebx, manager pushed): a structure of type 1 is hit.
void SiegeFortressMgr_Sub6352C0(DWORD dwFortressID, CGObjChar* pAttacker, int nDamage,
                                CSiegeFortressMgr* pMgr);
// sub_630F90 (character in esi): the siege entry of a character, NULL without one.
void* SiegeFortressMgr_Sub630F90(CGObjChar* pChar);
// sub_6317D0 (attacker in eax; the manager, the character and the damage pushed).
void SiegeFortressMgr_Sub6317D0(CGObjChar* pAttacker, CSiegeFortressMgr* pMgr, CGObjChar* pChar,
                                int nDamage);
// sub_635290 (the manager, the attacker and the killed character pushed): a kill in a siege.
void SiegeFortressMgr_Sub635290(DWORD dwFortressID, CSiegeFortressMgr* pMgr,
                                CGObjChar* pAttacker, CGObjChar* pChar);
// sub_631050 (all pushed): the kill of a character with a siege entry.
void SiegeFortressMgr_Sub631050(CSiegeFortressMgr* pMgr, DWORD dwFortressID,
                                CGObjChar* pAttacker, CGObjChar* pChar, void* pEntry);

// ---------------------------------------------------------------------------------------------
// Provided by the other parts: what the enemy and attack check slots call.

class CBattleArenaManager;
class CFlagWorldManager;
class CGameWorldMgr;
class CGObjPC;
class CSiegeFortress;

// GS96: sub_667700 (world / layer in eax, manager in ecx): the arena world check of slot 396 /
// CGObjPC slot 411 (sub_6676C0 BattleArenaManager_HasWorld is the one of slot 410).
BOOL BattleArenaManager_Sub667700(CBattleArenaManager* pMgr, const DWORD* pdwWorldLayer);
// GS90: sub_64A6F0 (manager in eax): the DWORD +0 of the flag world manager (0: no flag world
// is running; IDA's CTJ_PenaltyKeeper::GetField_0x0, a folded getter).
DWORD FlagWorldManager_GetState(CFlagWorldManager* pMgr);
// GS80: sub_60E4D0: the trijob state of the trijob block of a player (+0x1FB4).
BYTE TrijobBlock_Sub60E4D0(void* pBlock);
// GS77: sub_5F89E0 (manager in esi, the world pushed): a siege world allows the attack of the
// fortress gate (CGObjPC slot 395, 0x3046 when not).
BOOL GameWorldMgr_Sub5F89E0(CGameWorldMgr* pMgr, DWORD dwWorld);
// GS77: sub_5F87E0 (manager in ecx, the world / instance pushed): the open state of an instance
// world (the Seth temple teleport, sub_52B040).
BYTE GameWorldMgr_Sub5F87E0(CGameWorldMgr* pMgr, DWORD dwWorldKey);
// GS80: sub_60E690 (object in eax; the trijob block of the player and the packet pushed): the
// trijob part of a select answer (sub_52B040).
struct PC_TRIJOB_BLOCK;
class CMsg;
void TrijobBlock_Sub60E690(CGObjChar* pTarget, PC_TRIJOB_BLOCK* pBlock, CMsg* pMsg);
// GS85: the DWORD +0x0C of a fortress (IDA's CGObjPC::GetField_0xC): set while the gate of the
// fortress may not be attacked (0x3040).
inline DWORD SiegeFortress_GetDword0C(CSiegeFortress* pFortress)
{
    return *(DWORD*)((BYTE*)pFortress + 0x0C);
}
// GS9x: sub_6560C0 (__stdcall): the timed jobs of a manager advance by the seconds (the body of
// CTimedJobManagerForPet::Update, GObjCOS_Pet.h; CGObjPC slot 415 passes +0x1DFC).
void TimedJobManager_Update(void* pMgr, float fSeconds);

// The skill block (CGObjChar +0xA30) +0x1E8: the object that forces the target of a character
// (+0x18 -> +0x28: the game ID of the target), NULL without one.
inline void* GObjChar_GetForcedTarget(CGObjChar* pChar)
{
    return *(void**)((BYTE*)pChar + 0xC18);
}
inline DWORD ForcedTarget_GetTargetID(void* pForced)
{
    return *(DWORD*)(*(BYTE**)((BYTE*)pForced + 0x18) + 0x28);
}

// ---------------------------------------------------------------------------------------------
// GObjCombat.cpp / GObjPC_Combat.cpp: the helpers of this part the other parts call.

// The safe body mode test of the attack checks (inlined): the character in body mode 2 or the
// target in 2 .. 4 (0x3020).
BOOL GObjChar_IsSafeBodyMode(CGObjChar* pChar, CGObjChar* pTarget);
// sub_52BBD0 (TypeID in eax; CGObjChar slot 394): a COS of TypeID 1-2-3-7.
BOOL TypeID_Is1_2_3_7(const WORD* pwTypeID);
// sub_5297E0 (job in bl, player in edi, error pushed; sub_605120): the player may enter the job
// mode byJob: *pwError 1 and TRUE; 4 gives 1 and FALSE; else 0x189E (another trijob), 0x189F (no
// nickname: FALSE is the 0 of lstrlenA), 0x18A2 (a PK region), 0x18A0 (in a party or a party
// matching).
BOOL GObjPC_CanEnterJobMode(BYTE byJob, CGObjPC* pPC, WORD* pwError);
// sub_529880 (player in esi; sub_52CA60 jumps to it for CSiegeWorldContextController::vf07,
// sub_604E40): no stall, alive, no trade state and the state byte 7 not 1 / 3.
BOOL GObjPC_IsFreeForJobMode(CGObjPC* pPC);
// sub_52CA50 (error in eax; CSiegeWorldContextController::vf06): 0x18A2, FALSE.
BOOL SiegeWorldContext_RefuseJobMode(WORD* pwError);
