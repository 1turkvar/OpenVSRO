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
//   0x3006 not attackable, 0x3009 no target / gone, 0x3010 out of sight (arena),
//   0x3016 .. 0x3018 PK level / limits, 0x3019 job PvP, 0x3020 a safe body mode,
//   0x3022 a party member, 0x3024 a trader against a weak hunter, 0x3025 a teenage server,
//   0x3027 the job state does not match, 0x303C .. 0x3046 the siege checks.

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
