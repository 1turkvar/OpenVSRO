#pragma once

#include <winsock2.h>
#include <windows.h>

// GObjPC_Basic.cpp: the small slots of CGObjPC (command source, job, the world context
// controller, the ticks) and the equipment / cooldown helpers of 0x4E5920 .. 0x4EB850. The
// helpers other parts already call are declared where those parts declared them
// (GCharAutoCommandActor.h, GItemCOSSummoner.h, GItemEquip.h, GItemExpendable.h).

class CGObjPC;
class CGObjChar;
class CGItem;
class CGStorage;
class CGObjPC_COSManager;
class RefObjCommon;

// ---------------------------------------------------------------------------------------------
// Defined in GObjPC_Basic.cpp, not declared elsewhere yet

// sub_4E5940 (player in eax): byte 0x11 of the state block is 1.
BOOL GObjPC_IsStateByte11Set(CGObjPC* pPC);
// sub_4E67B0 (player in esi; CGObjPC::vf306 / vf307): the potion recoveries emptied, the
// asynchronous job of type 0 with (6, 6) removed, the DWORD +8 of the state block 0.
void GObjPC_ResetOnDie(CGObjPC* pPC);
// sub_4EAD80 (out in eax, player in ecx): the TypeID of the item in inventory slot 7 (the
// shield / second hand), 0 without one or for a broken one.
WORD* GObjChar_GetSlot7TypeID(WORD* pOut, CGObjChar* pChar);
// sub_4EADC0 (index in eax, player in edx, out in ecx): the TypeID of the equipment of the
// armour slot of the index (the table 0xC63F44: 0x80000000, 0, 2, 1, 4, 3, 5); 0 for an index
// above 6, an empty slot, an item that is not an equipment or a broken one.
WORD* GObjChar_GetArmorTypeID(int nIndex, CGObjChar* pChar, WORD* pOut);
// sub_4EAE20 (out in eax, player in ecx): the TypeID of the item in avatar slot 4, 0 without
// one.
WORD* GObjChar_GetAvatarSlot4TypeID(WORD* pOut, CGObjChar* pChar);
// sub_4EB590 (player in eax, value in esi): slot 8 (+0x20) of the world context controller
// with the value (asserted, 0 without a controller).
int GObjPC_CallController8(CGObjPC* pPC, int nValue);
// sub_4E73D0 (job in edx, player in ecx) / sub_4E9110 (job in eax, player pushed): the
// asynchronous query of the player succeeded / failed (CGObjPC::vf373).
class AQ_Base;
void GObjPC_OnQuerySucceeded(CGObjPC* pPC, AQ_Base* pJob);
void GObjPC_OnQueryFailed(AQ_Base* pJob, CGObjPC* pPC);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Basic.cpp calls

// GS36: sub_4EB860 (__thiscall, 0 pushed) / sub_4EBA60 (__stdcall player, 0): the training camp
// jobs of the 60 s tick ("Failed TO Post AQ_TrainingCamp!"); sub_4F1550 (player in eax): the
// avatar inventory (sub_4B9060) of the 10 s tick; sub_4F1560 (player in esi): the 600 s tick.
void GObjPC_Sub4EB860(CGObjPC* pPC, int nZero);
void __stdcall GObjPC_Sub4EBA60(CGObjPC* pPC, int nZero);
void GObjPC_Sub4F1550(CGObjPC* pPC);
void GObjPC_Sub4F1560(CGObjPC* pPC);
// GS38: sub_4FCEF0 (reference object in eax, manager in ecx): 1 when the COS of the reference
// object may be summoned, else the error; sub_4FCDA0 (__stdcall manager, killed object): the
// COS of the player share the kill.
WORD COSManager_CanSummonCOS(CGObjPC_COSManager* pMgr, const RefObjCommon* pRefCOS);
void __stdcall COSManager_OnKill(CGObjPC_COSManager* pMgr, CGObjChar* pKilled);
// GS63: sub_59E650 (skill block in eax, weapon TypeID pushed).
int SkillBlock_Sub59E650(void* pBlock, WORD wWeaponTypeID);
// GS76 / GS77: the slots of the world context controller (GameWorldContextEX +0x64) beyond
// GObjChar.h's: 4 (+0x10), 6 (+0x18), 8 (+0x20), 11 (+0x2C), 12 (+0x30).
int WorldContextController_Slot4(void* pController, CGObjChar* pChar, DWORD dwArg1,
                                 DWORD dwArg2);
void WorldContextController_Slot6(void* pController, CGObjChar* pChar, DWORD dwKind,
                                  WORD* pwResult);
int WorldContextController_Slot8(void* pController, CGObjChar* pChar, int nValue);
void WorldContextController_Slot11(void* pController, CGObjChar* pChar);
void WorldContextController_Slot12(void* pController, CGObjChar* pChar);
