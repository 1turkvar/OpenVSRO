#pragma once

#include <winsock2.h>
#include <windows.h>
#include "EngineCommon/EngineMath.h"             // Vector3

class CGObjPC;
class CGObjChar;

// GObjPCState.h: the bytes of the state block of a player (PC_STATE_BLOCK, CGObj +0x30) and
// the free helpers of the CGObjPC bodies of GObjPC_State.cpp / GObjPC_Life.cpp / GObjPC_World.cpp.
// The setters GObjChar_4E0B20 / 4E0B50 / 4E0C10 / 4E0C60 are declared in GameServerExtern.h.

enum PC_STATE_BYTE
{
    PC_STATE_ASYNC_QUERY    = 0x04, // slot 342 of CGObjChar
    PC_STATE_TRADE          = 0x06, // the trade / stall state (9: a stall)
    PC_STATE_PK             = 0x0C, // sub_4E2940 (state message kind 7); slot 321: 1 or 2
    PC_STATE_0D             = 0x0D, // sub_4E2910 (kind 8)
    PC_STATE_RIDING         = 0x0E, // slot 336
    PC_STATE_JOB            = 0x0F, // slot 71, sub_4E0B20; 4 after the constructor
    PC_STATE_TELEPORT       = 0x10, // slot 72, sub_4E0B50 (kind 11)
    PC_STATE_11             = 0x11, // sub_4E0C10 (2, 3, 5 on leaving, 1 at the town guard)
    PC_STATE_12             = 0x12, // sub_4E0C20
    PC_STATE_13             = 0x13, // sub_4E0C60 / sub_4E0D50 (a job of type 14)
    PC_STATE_14             = 0x14, // sub_4E0DB0
};

// GObjPC_State.cpp
void GObjPC_SetStateByte12(CGObjPC* pPC, BYTE byValue);             // sub_4E0C20
void GObjPC_StartState13Job(CGObjPC* pPC, void* pTarget);           // sub_4E0D50
void GObjPC_SetStateByte14(CGObjPC* pPC, BYTE byValue);             // sub_4E0DB0
void GObjPC_SetStateByte0D(BYTE byValue, CGObjPC* pPC);             // sub_4E2910
void GObjPC_SetPKState(CGObjPC* pPC, BYTE byValue);                 // sub_4E2940
BOOL GObjPC_IsClientKind3(CGObjPC* pPC);                            // sub_4E00D0

// GObjPC_Life.cpp
// sub_4E1120 (player in edi; CGObjPC::vf212): HP / MP of an empty record, the PK state, the
// penalty, the job state and the job of the equipped suit.
void GObjPC_InitStates(CGObjPC* pPC);
// sub_4E30D0 (player in esi; CGObjPC::vf212, sub_4E4D90, sub_59C4E0, sub_59FD60): the
// experience / skill point rates from the level and the highest mastery level.
void GObjPC_UpdateExpRates(CGObjPC* pPC);

// GObjPC_World.cpp
void GObjPC_CloseTradeAndStall(CGObjPC* pPC);                       // sub_4DEF00
void GObjPC_LeaveWorldMembers(CGObjPC* pPC, BYTE byReason);         // sub_4DEF90
int GObjPC_ReleaseCmdSource(CGObjPC* pPC, BYTE byReason);           // sub_4E0050
void GObjPC_EraseFromMap2030(CGObjPC* pPC, DWORD dwGameID);         // sub_4E2570
// sub_4E00F0
void GObjPC_GetSavedPlace(CGObjPC* pPC, WORD* pwRegion, Vector3* pPos, WORD* pwWorld);
void GObjPC_GetTeleportPoint(const void* pTeleport, WORD* pwRegion, Vector3* pPos,
                             WORD* pwWorld);                        // sub_4E0A40
void GObjPC_SaveDeathPoint(CGObjPC* pPC);                           // sub_4E0330

// GObjPC_Enter.cpp (CGObjPC::vf391): the siege fortress notices 0x385F.
void GObjPC_SendFortressGuildInfo(CGObjPC* pPC);                    // sub_4E04D0
void GObjPC_SendFortressInfoA(CGObjPC* pPC, DWORD dwFortress);      // sub_4E05A0
void GObjPC_SendFortressInfoB(CGObjPC* pPC, DWORD dwFortress);      // sub_4E0680
void GObjPC_SendFortressInfoC(CGObjPC* pPC, DWORD dwFortress);      // sub_4E0750
// GObjPC_TrainingCamp.cpp: sub_4E4410 (player in esi, kind pushed; CGObjPC::vf391): the camp buff of
// slot 0 of the member (kind 1 while minutes are left, 7 when it expired).
void GObjPC_Sub4E4410(CGObjPC* pPC, BYTE byKind);

// GObjPC_Inventory.cpp
BOOL __stdcall GObjPC_HasExInventoryQuest(CGObjPC* pPC);            // sub_4E13B0
BOOL GObjPC_SendChest(CGObjPC* pPC);                                // sub_4E1B70
BOOL GObjPC_SendGuildChest(CGObjPC* pPC);                           // sub_4E1CB0

// GObjPC_PK.cpp
void GObjPC_ClearState2178(CGObjPC* pPC);                           // sub_4E1EF0
void GObjPC_OnAttacked(CGObjChar* pAttacker, CGObjPC* pPC);         // sub_4E1DF0
void GObjPC_OffsetTrijobExp(CGObjPC* pPC, int nAmount);             // sub_4E2830
void GObjPC_OnKill(const BYTE* pAttack, CGObjPC* pPC, CGObjChar* pTarget,
                   CGObjChar* pHit);                                // sub_4E1F60
BYTE __stdcall GObjPC_GetRelationMask(CGObjPC* pPC, DWORD* pdwLast); // sub_4E2260
int GObjPC_GetCommonRelation(BYTE byMaskA, BYTE byMaskB, CGObjPC* pA,
                             CGObjPC* pB);                          // sub_4E2730
BOOL GObjPC_CanAttackInRelation(int nRelation, CGObjPC* pA, CGObjPC* pB,
                                int nFlag);                         // sub_4E23E0
BOOL GObjPC_IsHostileTo(CGObjPC* pB, CGObjPC* pA);                  // sub_4E2200
void GObjPC_OnAttackPC(CGObjPC* pPC, CGObjChar* pOther, int nFlag); // sub_4E25C0

// GObjPC_Params.cpp: sub_4E2C30 (__cdecl, place in edi; CGObjPC::vf215).
struct GOBJ_PLACE;
BOOL GObjPC_RandomizeSpawnPlace(GOBJ_PLACE* pPlace, BYTE byRace, GOBJ_PLACE* pOut, int nFlag);

// GObjPC_Gold.cpp
void GObjPC_SendStatUpdate(CGObjPC* pPC, BYTE byKind, DWORD dwValue);  // sub_4E3FB0
void GObjPC_PayGold500000(CGObjPC* pPC);                             // sub_4E4140
void GObjPC_PayGold100000(CGObjPC* pPC);                             // sub_4E4650

// GObjPC_TrainingCamp.cpp (sub_4E4410 above)
// sub_4E4580: GObjPC_4E4580 (GameWorldExtern.h).
void GObjPC_Sub4E4170(CGObjPC* pPC);                                 // sub_4E4170
void GObjPC_SaveUpExp(CGObjPC* pPC, int* pnExp);                     // sub_4E4250
void GObjPC_TakeDonorBuffPoints(CGObjPC* pPC, int* pnLeft, int* pnTaken,
                                DWORD* pdwDonor);                    // sub_4E42B0
void GObjPC_Sub4E4340(CGObjPC* pPC);                                 // sub_4E4340
int GObjPC_Sub4E4360(CGObjPC* pPC);                                  // sub_4E4360
int GObjPC_Sub4E43A0(CGObjPC* pPC);                                  // sub_4E43A0
int GObjPC_Sub4E43E0(CGObjPC* pPC);                                  // sub_4E43E0
void GObjPC_OnGainExpInCamp(CGObjPC* pPC, int* pnExp, int* pnLeft, int* pnTaken,
                            DWORD* pdwDonor, BYTE byKind);           // sub_4E41F0
WORD GObjPC_CheckCreateCamp(CGObjPC* pPC, DWORD* pdwOut);            // sub_4E4680
WORD GObjPC_CheckCampLeaderRequest(CGObjPC* pPC, DWORD* pdwOut);     // sub_4E4780
WORD GObjPC_CheckCampInvite(CGObjPC* pPC, DWORD dwGameID);           // sub_4E4800
WORD GObjPC_CheckCampJoin(CGObjPC* pPC, CGObjPC* pInviter);          // sub_4E4890
WORD GObjPC_CheckCampLeaderAction(CGObjPC* pPC);                     // 0x4E4950
WORD GObjPC_CheckCampLeader(CGObjPC* pPC);                           // sub_4E4A10
WORD GObjPC_CheckCampLeader2(CGObjPC* pPC);                          // sub_4E4A90
WORD GObjPC_CheckCampApply(CGObjPC* pPC);                            // sub_4E4AA0
