#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>

#include "ServerCommon/GameWorldCommon.h"   // sGameWorldCreateParam

class CMsg;
class CGameReferenceData;
struct PC_BLOCK_22C0;

// GObjPC_TailHelpers.cpp: small helpers the compiler emitted after the members of CGObjPC
// (0x4F2A80 .. 0x4F8A50): inlined members of other classes, and the collection book calls of
// the player (CGObjPC slots 207 .. 210 and GObjPC_RegisterCollectionBookItem).

// The request of an instance world (0x30 bytes): the world and the layer, then the create
// parameters (CGameWorldMgr::CreateInstanceWorld takes the first DWORD as the key and the
// parameters). The teleport answer of the player and the quest scripts (CQNO_*::vf103) build it
// on the stack.
struct GAMEWORLD_CREATE_REQUEST
{
    // sub_4F37F0 (__stdcall): world and layer 1, the parameters constructed.
    GAMEWORLD_CREATE_REQUEST();
    // sub_4F3850 (__stdcall): the parameters destructed.
    ~GAMEWORLD_CREATE_REQUEST();

    WORD                    wWorldID;       // +00
    WORD                    wLayer;         // +02
    sGameWorldCreateParam   Param;          // +04
};
C_ASSERT(FIELD_OFFSET(GAMEWORLD_CREATE_REQUEST, Param) == 0x04);
C_ASSERT(sizeof(GAMEWORLD_CREATE_REQUEST) == 0x30);

// sub_4F8240 (data in eax, message in esi; sub_530D60): the WORD +0 and the BYTEs +2 / +3 of the
// data (the four bytes +0x20 of the game in the 0x3027 message).
void Msg_WriteWordByteByte(const BYTE* pData, CMsg* pMsg);
// sub_4F8820 (TypeID in eax; sub_4F2B50): TypeID 4-1-1-1.
BOOL TypeID_Is4_1_1_1(const WORD* pwTypeID);
// sub_4F8860 (time in ecx, out in esi; sub_4F0A00): the time packed into one DWORD from bit 0:
// year - 2000 (6 bits; wYear - 16), month (4), day (5), hour (5), minute (6), second (6).
DWORD* SystemTime_Pack(const SYSTEMTIME* pTime, DWORD* pdwOut);
// sub_4F88D0 (object in eax; CGObjPC::vf309): the first element of the std::vector of 4-byte
// elements at +0x3C of the object (see Vector3C_Size, GObjPC.h), 0 when it is empty.
DWORD Vector3C_Front(const void* pObj);
// sub_4F89F0 (map in eax, key pushed; CGObjPC::vf309, CGameWorld_Siege::vf43, sub_4F2B50,
// sub_6A7460, sub_6B5200, sub_6E3570, sub_6E4960): the value of the key, NULL without one.
typedef std::map<DWORD, void*> DwordPtrMap;
void* DwordPtrMap_Find(DwordPtrMap* pMap, DWORD dwKey);
// sub_4F8A50 (name in edx, reference data in esi; CBasicQuest::vf99, CGObjPC::vf139,
// CNormalEvent::vf26, sub_51DE90, sub_6A61B0, sub_6ADB60, sub_6AE030, sub_865910): the value of
// the code name in the hash map +0xB0C of the game reference data, 0 without one.
DWORD GameReferenceData_FindB0CByName(const char* pszName, CGameReferenceData* pRef);

// ---------------------------------------------------------------------------------------------
// Provided by GS103 (the collection book of the player, PC_BLOCK_22C0)

// sub_69E790 (__stdcall): the item of the code name registered in its theme.
BOOL __stdcall CollectionBook_RegisterItem(PC_BLOCK_22C0* pBlock, const char* pszCodeName);
// sub_69E9B0 (name in esi, block pushed) / sub_69EAA0 (ID in esi, block pushed): the theme is
// accomplished (logged for an unknown theme).
BOOL CollectionBook_IsThemeAccomplishedByName(const char* pszTheme, PC_BLOCK_22C0* pBlock);
BOOL CollectionBook_IsThemeAccomplished(DWORD dwThemeID, PC_BLOCK_22C0* pBlock);
// sub_69EB00 (name in esi, block pushed): the item of the code name is registered.
int CollectionBook_IsItemRegisteredByName(const char* pszCodeName, PC_BLOCK_22C0* pBlock);
// sub_69EC00 (slot in eax, theme in edi, block pushed): the slot of the theme is registered.
int CollectionBook_IsItemRegistered(DWORD dwSlot, DWORD dwThemeID, PC_BLOCK_22C0* pBlock);
