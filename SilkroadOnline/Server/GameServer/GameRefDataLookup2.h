#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

class CGameReferenceData;
class CInstanceQuot;
struct RefGachaCode;
struct RefGachaItemSetRow;
struct RefTeleLink;
struct RefTeleportRow;

// GameRefDataLookup2.cpp: the reference data lookups and record setters of SR_GameServer
// 0x4CC460 .. 0x4CCB50 (used by the NPC NPCs, the triggers, the merchants and the siege). The
// containers of CGameReferenceData are reached by their offsets (as in GameRefDataLookup.cpp).
// The game server's reference data begins with the members of CReferenceData (the gacha codes
// +0x11C, the win / lose rewards +0x104).

// sub_4CC460 (reference data in eax; the event zone triggers, sub_4C95C0, sub_634C90): the event
// zone of the map +0xD0 whose ZoneName (std::string +8) equals strName (case-insensitive), NULL
// without one.
const BYTE* GameReferenceData_FindEventZoneByName(CGameReferenceData* pRef,
                                                  const std::string& strName);

// sub_4CC5A0 (record in eax, amount in ecx; sub_4C8D10): the CurStockAmount column (group 2).
void InstanceQuot_SetCurStockAmount(CInstanceQuot* pRecord, int nAmount);

// sub_4CC780 / sub_4CCA10 (gacha code in eax): the code name begins with "LOSE" / "WIN".
BOOL RefGachaCode_IsLose(const RefGachaCode* pCode);
BOOL RefGachaCode_IsWin(const RefGachaCode* pCode);

// sub_4CC5D0 (reference data in edi, key in eax, roll in bx; sub_4C7E20): for a "LOSE" gacha code
// of the key the first reward of the key's set whose key is not below the roll (0 .. 9999,
// asserted); NULL without a code, a "LOSE" code or a set. A roll above every key throws (the
// checked iterator of the end).
const RefGachaItemSetRow* GameReferenceData_RollLoseReward(CGameReferenceData* pRef,
                                                           DWORD dwKey, WORD wRoll);
// sub_4CC9D0 (reference data in edi, key in esi; sub_4C7E20): for a "WIN" gacha code of the key
// the reward dwItemKey of the key's set, NULL without one.
const RefGachaItemSetRow* GameReferenceData_FindWinReward(CGameReferenceData* pRef, DWORD dwKey,
                                                          DWORD dwItemKey);

// sub_4CCAA0 (reference data in eax, RefObjID in ebx; sub_4C7920): the silkmall entry of the map
// +0x170 whose DWORD +0x28 is dwRefObjID (the NPC of the shop), NULL without one.
const BYTE* GameReferenceData_FindSilkmallEntryByNPC(CGameReferenceData* pRef,
                                                     DWORD dwRefObjID);

// sub_4CCB50 (teleport in eax; CGObjPC::vf309, sub_4F2B50): the number of links.
int RefTeleport_GetLinkCount(const RefTeleportRow* pTeleport);
// 0x4CCB10 (teleport in ecx, index in esi; sub_4F2B50): link nIndex, NULL out of range.
RefTeleLink* RefTeleport_GetLink(const RefTeleportRow* pTeleport, int nIndex);
