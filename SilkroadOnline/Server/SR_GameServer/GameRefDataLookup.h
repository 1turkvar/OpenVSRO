#pragma once

#include <winsock2.h>
#include <windows.h>
#include <hash_map>
#include <map>
#include <string>
#include <vector>

class CGameReferenceData;
class CInstanceItem;
class RefObjItem;
struct ITEM_OPTION_BLOCK;

// 0xC82580 / 0xC82584: the two rand() values of the last (rand2 << 15 | rand1) % 1000000 draw
// (RefMagicOptGroupByName::PickLevelByProb; the same inlined draw in sub_724400, sub_724A00,
// sub_724E30 and CGameTriggerAction_MONSTER_LOAD_MONSTER::vf03 writes them too).
extern int g_nRandLow;      // 0xC82580
extern int g_nRandHigh;     // 0xC82584

// GameRefDataLookup.cpp: lookups of the game server's reference data (CGameReferenceData,
// GS121) used by the expendable items, the quests and the siege. The containers are reached by
// their offsets until the class is ported (as in GameRefData.cpp).

// sub_4A1D30 (reference data in eax, name in edi; CBasicQuest::vf54, sub_4A0780, sub_69E790,
// sub_69EB00): the entry of the map +0xB7C (std::map<std::string, ...*>), NULL without one.
const BYTE* GameReferenceData_FindQuestByName(CGameReferenceData* pRef,
                                              const std::string& strName);
// The collection book themes of the reference data (NULL without one): sub_6A0C30 (reference
// data in eax, name in edi; CBasicQuest::vf19, sub_69E9B0) by code name (+0xB70), sub_6A0DD0
// (reference data in eax, ID pushed; CBasicQuest::vf54, the collection book) by ID (+0xB64).
// sub_6A0B30 (theme ID in eax, reference data pushed, slot in esi; sub_69EC00): the item of the
// slot of the theme (1 .. the item count - 1), NULL for another slot or an unknown theme.
struct RefCollectionBookTheme;
struct RefCollectionBookItem;
RefCollectionBookTheme* GameReferenceData_FindCollectionBookTheme(CGameReferenceData* pRef,
                                                                  const std::string& strName);
RefCollectionBookTheme* GameReferenceData_FindCollectionBookThemeByID(CGameReferenceData* pRef,
                                                                      DWORD dwThemeID);
RefCollectionBookItem* GameReferenceData_FindCollectionBookItem(CGameReferenceData* pRef,
                                                                DWORD dwThemeID, DWORD dwSlot);
// sub_5991A0 (reference data in eax, code name in edi; CBattleArenaInfoFlag::vf01,
// CBattleArenaInfoPoint::vf01, CDataDrivenGameWorld::vf57, sub_5990F0): the entry of the map
// +0xAA4 (std::map<std::string, std::vector<0x4C-byte record>>; the record's std::string +4 is
// a code name): a pointer to the vector, NULL without one.
const BYTE* GameReferenceData_FindAA4ByName(CGameReferenceData* pRef, const std::string& strName);
// sub_5990F0 (reference data in eax, group name in ecx, record name pushed; sub_596E50): the
// record of the group strGroup (map +0xAA4) whose code name (std::string +4) equals strName
// (CompareStringA, case-insensitive), NULL without the group or the record.
const BYTE* GameReferenceData_FindAA4Record(CGameReferenceData* pRef, const std::string& strGroup,
                                            const std::string& strName);
// sub_4A1F00 (map in eax): MapFindValue of a std::map<DWORD, ...*> (the optional teleports
// +0xA8C of the reference data for sub_4A00C0).
const BYTE* GameReferenceData_FindOptionalTeleport(CGameReferenceData* pRef, DWORD dwID);
// sub_4A1ED0 (teleport in ecx): TRUE when the level lies within the WORD bounds +0x2E / +0x30
// (both set; otherwise any level).
BOOL RefOptionalTeleport_IsLevelInRange(const BYTE* pTeleport, BYTE byLevel);
// sub_4A2030 (reference data in edx; sub_49EB10, sub_634350, sub_634FD0): the entry of the
// vector +0xA34 whose name (std::string +4) equals strName (case-insensitive), NULL without one.
const BYTE* GameReferenceData_FindA34ByName(CGameReferenceData* pRef, const std::string& strName);
// sub_4A21E0 (reference data in ecx; sub_49EA20, sub_49EB10, sub_4C95C0, sub_634xxx): the ID of
// the siege fortress the parameter REF_SIEGE_FORTRESS of the game world names, 0 without one.
DWORD GameReferenceData_FindFortressIDOfWorld(CGameReferenceData* pRef,
                                              const std::string& strWorldCodeName);
// sub_4A23D0 (group in ecx; CDataDrivenGameWorld::vf55, CDataDrivenWCC_NormalizeA::vf02,
// sub_4A21E0, sub_5F5B60) / sub_4A2490 (group string in eax, reference data in ecx): the value
// of the parameter strName of type "STRING" in the group into strOut. FALSE without one.
BOOL GameReferenceData_GetParamString(const char* pszGroup, CGameReferenceData* pRef,
                                      const std::string& strName, std::string& strOut);
// sub_4A25C0 (code name in eax, reference data in ecx; sub_49E620): value byIndex (1 .. 110)
// of the list the map +0xA44 holds for the OrgObjID of the reference object; 0 without one.
DWORD GameReferenceData_GetObjListValue(const std::string& strCodeName, CGameReferenceData* pRef,
                                        BYTE byIndex);
// sub_4A2B00 (reference data in eax, value in ebx; sub_49DC80): one of the entries the multimap
// +0xA0C holds for dwKey has dwValue at +8.
BOOL GameReferenceData_HasA0CValue(CGameReferenceData* pRef, DWORD dwValue, DWORD dwKey);

// sub_4A2CE0 (key in eax, map in ecx; sub_49AFE0, sub_49DC80): value byIndex of the list of the
// key, 0 when the list is not longer than byIndex.
typedef stdext::hash_map<std::string, std::vector<DWORD>*> RefValueListMap;
DWORD RefValueListMap_Get(const std::string& strKey, RefValueListMap* pMap, BYTE byIndex);

// The siege lookups of the reference data (chunk 3).

// sub_63BBC0 (reference data in edx, fortress ID and name pushed; sub_633910, sub_633C40): the
// siege fortress of the ID in the vector +0x9FC has the request NPC (RequestNPCName128, compared
// without case) strName.
BOOL GameReferenceData_IsFortressRequestNPC(CGameReferenceData* pRef, DWORD dwFortressID,
                                            const std::string& strName);
// sub_63BCA0 (reference data in eax, RefItemID in esi, fortress ID pushed; sub_632660,
// sub_632A50): the item forge entry of the fortress (multimap +0xA18) whose RefItemID (+8) is
// dwRefItemID, NULL without one.
const BYTE* GameReferenceData_FindItemForge(CGameReferenceData* pRef, DWORD dwRefItemID,
                                            DWORD dwFortressID);
// sub_63C1B0 (reference data in eax, skill ID in ebx; sub_62FE70): one of the bless buffs (map
// +0xA5C) has the RefBlessBuffID (+0xC) dwRefBuffID. al is the result; the upper bits of eax
// are those of the found entry pointer or of the map (what the binary leaves there).
DWORD GameReferenceData_IsSiegeBlessBuff(CGameReferenceData* pRef, DWORD dwRefBuffID);

// _AddMagicOptions (0x7276A0, __stdcall; callers sub_725720 and sub_726A70): rolls the magic
// options of pItem from the assign table of its reference item (g_aMagOptEachLevelTable of the
// Country, key TID3 | TID4 << 16), or takes them from pBlock when its flag 2 is set. MagParamNum
// is cleared first and set to the number added at the end. FALSE when the item gets no option
// (rand() % 101 > 30 for an item that is not equipment of Rarity 2 and has no given parameters,
// no assign entry, a given value out of range), TRUE otherwise.
BOOL __stdcall AddMagicOptions(const RefObjItem* pRefItem, CInstanceItem* pItem,
                               const ITEM_OPTION_BLOCK* pBlock);
