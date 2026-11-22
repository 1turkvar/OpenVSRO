#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/ChunkAllocator.h"

class CGObjPC;
class CMsg;
class CSiegeFortress;
class CSiegeFortressMgr;

// SiegeFortress.h: leaf functions of the siege fortresses (CSiegeFortress, found with
// SiegeFortressMgr_FindFortress, AQSiege.h) and of the fortress manager (CSiegeFortressMgr,
// GetSingleton_CSiegeFortressMgr). The classes come with later chunks.
//
// The layout of CSiegeFortress these functions use: +0x04 the record with the guild
// introduction (std::string +0x3C), +0x10 WORD (sub_6353A0), +0x24 std::map of the structures
// (CGObjSiegeStruct*; size +0x2C), +0x3C std::map of the requests by guild ID.

// sub_61CBA0 (fortress in eax; sub_62F940, the answer 0xB05E kind 25): the introduction text of
// the fortress's record +4 (std::string +0x3C), NULL without a record.
const char* SiegeFortress_GetGuildIntroduction(CSiegeFortress* pFortress);
// sub_61E000 (fortress in eax, message pushed; sub_634850, the answer 0xB05E kind 24): the
// number of structures (BYTE), then per structure its RefEventStructID and the minutes left of
// its build time (GetRefExcept3 minus the minutes since its MakeDate, at least 0). TRUE.
BOOL SiegeFortress_WriteStructRemainTimes(CSiegeFortress* pFortress, CMsg* pMsg);
// sub_62A270 (fortress in eax, guild ID pushed; Initialize_8, sub_5C3380, sub_61D3D0,
// sub_61D540): the request of the guild (map +0x3C), NULL without one.
void* SiegeFortress_FindRequest(CSiegeFortress* pFortress, DWORD dwGuildID);

// sub_61D300 (fortress in eax, guild ID pushed): SiegeFortress_IsAllianceGuild (GObj.h).
// sub_61D350 (fortress in esi, player in edi, error out in ebx): TRUE when the player is of the
// fortress's guild (TempGuildID of the record when set, else GuildID) and slot 71 of the player
// is 4; else *pwError 0x7C07 (another guild) / 0x7C06.
BOOL SiegeFortress_CheckGuildMember(CSiegeFortress* pFortress, CGObjPC* pPC, WORD* pwError);
// sub_61D980 (fortress in eax, message pushed): BYTE 1 when a request of the map +0x3C has the
// RequestType 0, else 0. eax: the write's leftover.
void SiegeFortress_WriteHasOpenRequest(CSiegeFortress* pFortress, CMsg* pMsg);
// sub_61D540 (Provided by chunk 27; the fortress info writer): one fortress for the guild into
// the stream; *pdwOut collects a value of the guild's fortresses.
class CMsgStream;
void SiegeFortress_WriteGuildInfo(CSiegeFortress* pFortress, CMsgStream* pStream, DWORD dwGuildID,
                                  DWORD* pdwOut);
// sub_62EBE0 (manager in ecx, stream in eax, guild ID pushed; sub_4E04D0): BYTE 0, the count of
// the fortresses (the map +4), every fortress (SiegeFortress_WriteGuildInfo), the period flags
// (1 siege, 2 request, 4 tax) and the collected DWORD. eax: the stream's write position before
// the DWORD; the caller ignores it.
class CSiegeFortressMgr;
void SiegeFortressMgr_WriteGuildInfo(CSiegeFortressMgr* pMgr, CMsgStream* pStream,
                                     DWORD dwGuildID);
// sub_62ED60 (manager in eax, spot ID pushed; CGObjChar::UseTeleport): 1 when a fortress has a
// structure on the spot, else 0.
int SiegeFortressMgr_HasStruct(CSiegeFortressMgr* pMgr, DWORD dwSpotID);
// sub_62EDF0 (manager in eax, spot ID in ebx; CGObjChar::UseTeleport, the game world): 1 when a
// fortress has a structure on the spot whose state (slot 405) is not 0, else 0.
int SiegeFortressMgr_HasActiveStruct(CSiegeFortressMgr* pMgr, DWORD dwSpotID);
// sub_61DA40 (message in edi, fortress in esi): the record's FortressID (4), TaxRatio (2) and
// Tax (8).
void SiegeFortress_WriteTaxInfo(CMsg* pMsg, CSiegeFortress* pFortress);
// sub_61D2E0 (fortress in eax; Provided by chunk 19): the alliance ID of the owner guild
// (SiegeFortress_GetOwnerGuild, Guild_GetAllianceID), 0 without an owner.
DWORD SiegeFortress_GetOwnerAllianceID(CSiegeFortress* pFortress);

// sSiegeQuestAccumulateDamage (CQue_sSiegeQuestAccumulateDamage; pool 0xD15810): the damage
// one guild accumulated for a siege quest. Only the fields sub_62E550 resets; the size comes
// with the pool's AllocItemBlock (later chunk).
struct sSiegeQuestAccumulateDamage
{
    DWORD   m_dw00;         // +00
    DWORD   m_dw04;         // +04
    DWORD   m_dw08;         // +08
    BYTE    m_by0C;         // +0C
    BYTE    m_bInUse;       // +0D
};

// 0xD15810: the pool (its dynamic initializer comes with a later chunk).
extern CChunkAllocatorST<sSiegeQuestAccumulateDamage> g_SiegeQuestAccumulateDamagePool;

// sub_62E550 (pointer in esi; sub_631D20): an entry in use is cleared and goes back to the pool;
// the pointer is set to NULL in any case. eax (the pointer or the pool's result) is ignored by
// the caller.
void SiegeQuestAccumulateDamage_Release(sSiegeQuestAccumulateDamage** ppEntry);
// sub_62E540 (__thiscall, ecx not used): an entry from the pool, the in-use byte set.
sSiegeQuestAccumulateDamage* SiegeQuestAccumulateDamage_New();
