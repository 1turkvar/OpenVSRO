#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/ChunkAllocator.h"
#include "GameServer/GObj.h"
#include "GameServer/GItem.h"

class CGObjPC;
class RefObjItem;

// GItemExpendable.cpp: the expendable item (CGItemExpendable, TypeID 3-3: potions, scrolls,
// ammunition, summon and guild items ...) and its pool getter GObjPool_New3_3 (GObjFactory.h).

// ---------------------------------------------------------------------------------------------
// Provided by GS21: CGItem (vftable 0xAE9384, 325 slots), the base of every item. Only what
// CGItemExpendable overrides or calls is declared; slot names stay neutral (vfNNN) until the
// owner names them. Slot 316 of CGItem is ReturnConst_1_4, 318 ReturnConst_0_4, 303 / 323
// ReturnConst_0_6, 304 nullsub_4, 305 nullsub_1; 300 .. 302, 314 and 315 are pure.

class CGItem : public CGObj
{
public:
    CGItem();                                                   // CGItem::ctor
    virtual ~CGItem();                                          // CGItem::dtor

    virtual void Reset();                                       // 0 (sub_48F8A0)
    virtual void Release();                                     // 214 (CGItem::vf214)

    virtual int vf300() = 0;                                    // 300
    virtual int vf301(WORD* pwError) = 0;                       // 301
    virtual int vf302(WORD* pwError) = 0;                       // 302
    virtual BYTE* vf303() { return 0; }                         // 303 (COS summoners: data)
    virtual void vf304();                                       // 304
    virtual void vf305() {}                                     // 305
    // 306 .. 309: the use of the item (the packet, the result code, ...).
    virtual WORD vf306(int* pnCount, CMsg* pMsg, DWORD dwArg3); // 306
    virtual void vf307(CMsg* pMsg, WORD* pwResult, DWORD dwArg3); // 307
    virtual void vf308(CMsg* pMsg, WORD* pwResult, DWORD dwArg3); // 308
    virtual void vf309(CMsg* pMsg, WORD* pwResult, int* pnUsed, DWORD dwArg4); // 309
    virtual int vf310();                                        // 310
    virtual int vf311();                                        // 311
    // 312: splits nCount off the stack into a new item.
    virtual CGItem* vf312(int nCount);                          // 312
    // 313: takes nCount off the stack, returns what is left.
    virtual int vf313(int nCount);                              // 313
    virtual int vf314() = 0;                                    // 314 the stack count
    virtual int vf315(int nCount) = 0;                          // 315 sets the stack count
    virtual int vf316(int nDelta) { return 1; }                 // 316 adds to the stack count
    virtual WORD vf317(DWORD dwArg1, DWORD dwArg2);             // 317
    virtual int vf318(DWORD dwArg1) { return 0; }               // 318
    virtual __int64 vf319();                                    // 319 the item's database ID
    virtual int vf320();                                        // 320
    virtual void vf321(CGObjPC* pOwner);                        // 321
    virtual int vf322();                                        // 322
    virtual int vf323() { return 0; }                           // 323
    virtual int vf324();                                        // 324

public:
    // +000 .. +14B CGObj
    CGObjPC*            m_pOwner;           // +14C the player that owns the item
};

C_ASSERT(FIELD_OFFSET(CGItem, m_pOwner) == 0x14C);

// ---------------------------------------------------------------------------------------------
// CGItemExpendable (vftable 0xAEB2B4, 331 slots; CBase vftable_4 0xAEB7E4; source
// GItemExpendable.cpp). Deleting destructor CGItemExpendable::vf01 (0x4A1C30) is compiler made.

class CGItemExpendable : public CGItem
{
public:
    // 0x49A8E0
    CGItemExpendable();
    // 0x49A940
    virtual ~CGItemExpendable();

    // 0x49A990 (shared with CGItemContainer slot 0): CGItem::Reset.
    virtual void Reset();                                       // 0
    // 0x49A880: back into the pool; logs a second delete. *ppObj becomes NULL.
    virtual void vf213(CGObj** ppObj);                          // 213
    // 0x49A9A0 (shared with CGItemContainer slot 214): CGItem::Release.
    virtual void Release();                                     // 214

    virtual int vf300() { return 0; }                           // 300 ReturnConst_0_6
    // 0x49A140 (both slots; shared with CGItemContainer / CGItemCOSSummoner ...): error 3.
    virtual int vf301(WORD* pwError);                           // 301
    virtual int vf302(WORD* pwError);                           // 302

    // 0x49ACA0: the use of the item by its owner (a player; otherwise asserted, 2). Dispatches by
    // TypeID3 / TypeID4 to slots 307 .. 309, 327 .. 330 or the helpers; *pnCount is the stack
    // count less the used amount (1, or what slot 309 / 328 say) when the result is 1. A
    // TypeID3 9 or 15 item is used up without an effect.
    virtual WORD vf306(int* pnCount, CMsg* pMsg, DWORD dwArg3); // 306
    // 0x49B9F0: the scrolls (TypeID3 3; the owner must be alive) by TypeID4: 1 resurrection /
    // thief den, 2 the summon scrolls (a COS of Params[0].Desc, "_<n>" of the m_setSlot level
    // step appended, or a monster next to the first target), 3 return, 4 the static avatar,
    // 5 the 0x7025 message to the shard manager, 6 .. 9 and 11 the siege items, 10 a timed
    // job.
    virtual void vf307(CMsg* pMsg, WORD* pwResult, DWORD dwArg3); // 307
    // 0x49B710: the potions (TypeID3 1: HP / MP potions, TypeID4 8 the cure of the body mode;
    // TypeID3 2: the status potions) with their cooldown.
    virtual void vf308(CMsg* pMsg, WORD* pwResult, DWORD dwArg3); // 308
    // 0x49C2B0: TypeID3 13 by TypeID4: 1 .. 3 a skill (Params[0]), 4 / 5 the services 3 / 9,
    // 6 resurrection, 7 the repair of the inventory, 8 the mutation of an armor (slot BYTE),
    // 9 the character model (DWORD, BYTE), 14 / 15 the data stream items (15 on the COS of a
    // summoner item), 16 the period of a 3-1-14 item, 17 the inventory expansion, 19 the
    // service of kind 11.
    virtual void vf309(CMsg* pMsg, WORD* pwResult, int* pnUsed, DWORD dwArg4); // 309

    // 0x49EDB0: NULL for a 3-3-13-15 item with bit 1 of its Params[5]; otherwise nCount
    // must be below the stack count (asserted), the stack keeps the rest and the clone
    // (slot 216) gets nCount.
    virtual CGItem* vf312(int nCount);                          // 312
    // 0x49EE80: the stack loses nCount (asserted below the count), returns the rest.
    virtual int vf313(int nCount);                              // 313
    // 0x49A150: the stack count (record Data).
    virtual int vf314();                                        // 314
    // 0x49A160: sets the stack count; a negative count is asserted and becomes 0.
    virtual int vf315(int nCount);                              // 315
    // 0x49A9B0: adds nDelta to the stack count, clamped to 0 .. MaxStack; returns the count.
    virtual int vf316(int nDelta);                              // 316
    // 0x49EEE0: 1 for a bullet (slot 25) and dwArg2 7, otherwise 0x180E.
    virtual WORD vf317(DWORD dwArg1, DWORD dwArg2);             // 317

    // New slots 325 .. 330.
    // 0x4A0740: GItemExpendable_IsFullStack (GItemExpendableUse.h, GS24).
    virtual int vf325();                                        // 325
    virtual void vf326() {}                                     // 326 nullsub_7
    // 0x49D240: the items of a pet: TypeID 1-4 / 5 / 7 an HP / MP potion of the pet (game ID
    // DWORD), 1-6 the revival of the dead pet of a summoner item (inventory slot BYTE), 1-9 its
    // HGP (COS ID DWORD), 2-7 a status potion of the pet. dwArg3 is the DWORD* that gets the
    // target's ID.
    virtual void vf327(CMsg* pMsg, WORD* pwResult, DWORD dwArg3); // 327
    // 0x49D8F0 (TypeID4 12): Params[0] minutes more rent time of the pet of a summoner item.
    virtual void vf328(CMsg* pMsg, WORD* pwResult, int* pnArg3, DWORD dwArg4); // 328
    // 0x49CF90: during the siege in a siege world the skill of Params[0] on an enemy (game ID
    // DWORD): not on the own guild / alliance (also of a pet's owner or a siege object).
    virtual void vf329(CMsg* pMsg, WORD* pwResult, DWORD dwArg3); // 329
    // 0x49CC80: the same on a damaged structure of the fortress of the owner's guild within the
    // item's Range, with the siege authority of Params[4].
    virtual void vf330(CMsg* pMsg, WORD* pwResult, DWORD dwArg3); // 330

private:
    // sub_49AA70 (item in ebx, HP out in edi): the amounts of a potion. Params[0] / [2] are
    // fixed HP / MP amounts, scaled by 1.02^(level - 1) and the parameters 1 / 2 of the owner
    // (/ 416 + 1); *pbOverTime 1. Otherwise Params[1] / [3] are percents of the maximum HP / MP
    // and *pbOverTime 0. Without any of the four nothing but the zero amounts is written.
    void GetPotionAmounts(int* pnHP, BOOL* pbOverTime, int* pnMP);
    // sub_49AC50 (item in eax, out in edi): Params[0 .. 5].
    void GetParams6(int* pnParams);
    // sub_49AFE0 (__fastcall: result, item; packet pushed): TypeID3 12, TypeID4 1 .. 3. 1: a
    // mercenary (Params[0].Desc the code name, at the owner's level) through an
    // AQ_COSManipulator; 2: the guild manager operations of Params[0] / [1] (1 or 2 each); 3: a
    // guild master item (guild level Params[2], Params[0] / 1000 and the ID go to the service
    // set as kind 2-3), logged as operation 0x51.
    void UseGuildItem(WORD* pwResult, CMsg* pMsg);
    // sub_49D890 (slot in al, item in edx, out in esi, result in edi; slot 309 / 328): the COS
    // summoner item (slot 21) in the owner's inventory slot 13 .. 111 (slot 350) whose data
    // (slot 303) has a DWORD +4; returns that DWORD with result 1. A slot out of range: 3;
    // otherwise 0x18B8. *ppItem is the slot's item (not for a slot out of range).
    DWORD FindSummonerItem(BYTE bySlot, CGItem** ppItem, WORD* pwResult);
    // sub_49ED20 (mode in al, result in ebx; reference pushed): the owner's guild (2 without);
    // mode 1 needs sub_5C5730 of the guild (0x18E5), mode 2 its absence (0x18E3); the member's
    // siege authority must share a bit with the low byte of Params[4] (0x18E6).
    BOOL CheckSiegeAuthority(BYTE byMode, WORD* pwResult, const RefObjItem* pRef);

    // The siege items of slot 307 (TypeID3 3). Each needs the siege authority of
    // CheckSiegeAuthority.
    // sub_49DC80 (packet in eax; TypeID4 6 / 7): a siege guard of the fortress (DWORD), at the
    // region (WORD) and position (3 floats) of the packet within Range of the owner; the guard is
    // the list entry (reference +0x904) of Params[0].Desc at the owner's level. TypeID4 6 needs
    // the siege running, 7 needs it stopped and the fortress below its MaxGuard.
    void SummonSiegeGuard(CMsg* pMsg, WORD* pwResult, int nTID4);
    // sub_49E0B0 (packet in eax; TypeID4 9): the same during the siege with the object of
    // Params[0].Desc itself.
    void SummonSiegeObject(CMsg* pMsg, WORD* pwResult);
    // sub_49E3F0 (packet in eax; TypeID4 8): the fortress structure of the spot (reference
    // +0xD0 entry of the packet's ID) during the siege: a 1-2-5-6 object is built, a 1-2-5-5
    // object upgrades the structure there.
    void UseFortressStructItem(CMsg* pMsg, WORD* pwResult);
    // sub_49EA20 (fortress ID in eax, spot in edi): builds the structure (below MaxBarricade).
    void BuildFortressStruct(DWORD dwFortressID, const BYTE* pSpot, const BYTE* pObj,
                             WORD* pwResult);
    // sub_49EB10 (__stdcall): the upgrade of the structure at the spot (the next object of the
    // reference +0xA34 entry of its code name) as a request of the fortress.
    void UpgradeFortressStruct(DWORD dwFortressID, const BYTE* pSpot, const BYTE* pObj,
                               WORD* pwResult);
    // sub_49E620 (__stdcall; TypeID4 11): the siege summon monster of Params[0].Desc at the
    // owner's level; Params[2] (e_SISFPI_Time) 1 / 2: during / outside the siege, Params[1]
    // (e_SISFPI_Place) 1 / 2: in / outside a siege world.
    void SummonSiegeMonster(WORD* pwResult);
};

// sub_49A840 (GObjFactory.h): an expendable from the pool (grown when empty; the pool's in-use
// count 0xCCF02C), Reset (slot 0) and marked alive (+0x140).

// sub_49A090 (item in eax, count in esi; CGObjNPC::vf398): the setter of slot 315 without the
// negative check; returns the count.
int GItem_SetCount(CGItem* pItem, int nCount);

// ---------------------------------------------------------------------------------------------
// The pool of the expendables (0xCCEFF0; dynamic initializer sub_4A0B50, atexit sub_4A0C20).

extern CChunkAllocatorST<CGItemExpendable> g_GItemExpendablePool;

// ---------------------------------------------------------------------------------------------
// Searches of the service set of a player (slot 374, OpenMarket.h).

struct GOBJ_SERVICE_SET;
struct GOBJ_SERVICE_ENTRY;

// sub_49A1D0 (set in eax; CGItemExpendable::vf309): TRUE when a service of kind 11 has a
// slot 27 value other than nValue.
BOOL GObjServiceSet_HasOtherKind11(GOBJ_SERVICE_SET* pSet, int nValue);
// sub_49A260 (set in eax, value in ebx): TRUE when a service of kind 10 has the slot 29 value.
BOOL GObjServiceSet_HasKind10(GOBJ_SERVICE_SET* pSet, int nValue);
// sub_49A2F0 (set in eax; CGObjPC::vf177 .. vf180 ...): the first entry of kind 5 with the
// slot 29 / slot 30 values, NULL when there is none.
GOBJ_SERVICE_ENTRY* GObjServiceSet_FindKind5(GOBJ_SERVICE_SET* pSet, int nValue29, int nValue30);
// sub_49A390 (player in esi, 11 arguments): sub_655BE0 on the service set, 0 without one.
int GObjPC_ServiceSetCall655BE0(CGObjPC* pPC, int nArg1, int nArg2, int nArg3, int nArg4,
                                int nArg5, int nArg6, int nArg7, int nArg8, __int64 nID64,
                                int nArg11);
// sub_49A400 (player in esi, kind in bl): sub_656570 on the service set, 0 without one.
int GObjPC_ServiceSetCall656570(CGObjPC* pPC, BYTE byKind);
// sub_49A430 (player in esi, value in ebx; CUsedItemLimit::vf07): GObjServiceSet_HasKind10 on
// the service set, 0 without one.
BOOL GObjPC_HasServiceKind10(CGObjPC* pPC, int nValue);
// sub_49A460 (player in esi; CUsedItemLimit::vf07): GObjServiceSet_FindKind5 found an entry.
BOOL GObjPC_HasServiceKind5(CGObjPC* pPC, int nValue29, int nValue30);
// sub_49A1B0 (block in eax; CGItemExpendable::vf307 with player +0xA30, sub_4AE590): the
// DWORD at the reference of the object the block points to (+0x1F0, its +0x18, then +8 and
// the pointer at +0x4A4), 0 without one.
DWORD GObjPC_Sub49A1B0(const BYTE* pBlock);

// Provided by the service set part (0x655BE0, 0x656570; GS90 range).
int GObjServiceSet_Sub655BE0(GOBJ_SERVICE_SET* pSet, int nArg1, int nArg2, int nArg3, int nArg4,
                             int nArg5, int nArg6, int nArg7, int nArg8, __int64 nID64,
                             int nArg11);
int GObjServiceSet_Sub656570(GOBJ_SERVICE_SET* pSet, BYTE byKind);

// ---------------------------------------------------------------------------------------------
// Provided by the CGObjPC part (GS34 .. GS36: 0x4E0AB0 .. 0x4EF450) and GS24 / GS25.

class CGObjChar;
// sub_4EB410 (item in esi; player, out pushed): the cooldown of the item allows its use;
// *pnCoolID gets its cooldown ID.
BOOL GObjPC_CheckItemCooldown(CGObjPC* pPC, int* pnCoolID, CGItem* pItem);
// sub_4E0AB0 (player in eax, cooldown ID in ebx, delay pushed): starts the cooldown.
void GObjPC_StartItemCooldown(CGObjPC* pPC, int nCoolID, float fDelay);
// sub_4EF450 (HP in ecx, MP in eax, flag in edx, player pushed): CPotionRecovery::Add of the
// player.
void GObjPC_AddPotionRecovery(CGObjPC* pPC, int nHP, int nMP, BOOL bOverTime);
// sub_4E4D00 (player in eax, kind in esi, one argument pushed).
void GObjPC_Sub4E4D00(CGObjPC* pPC, int nKind, int nArg);
// sub_4A56C0 (__stdcall; the status block of the player +0xD30): the cures / effects of a
// status potion (all six parameters, or three with a flag).
void GObjCharStatus_ApplyPotion(BYTE* pStatus, const int* pnParams6, int nArg2,
                                const int* pnParams3, const int* pnFlag);
inline BYTE* GObjPC_GetStatusBlock(CGObjPC* pPC)                    // +0xD30
{
    return (BYTE*)pPC + 0xD30;
}

// GS24 (GItemExpendableUse.h, GameRefDataLookup.h, PCStaticAvatar.h): the use helpers of the
// expendables, the reference data lookups and the static avatar (included by the .cpp).

// Provided by GS74 / GS76 / GS22 / GS24 and the guild manager part (0x5C7600 ..), for slot 306.
class CGuildCommon;
class CGuildManager;
class CManager_D6A98C;
inline CGuildCommon* GObjPC_GetGuild(CGObjPC* pPC)                  // +0x1CBC
{
    return *(CGuildCommon**)((BYTE*)pPC + 0x1CBC);
}
inline DWORD GObjPC_Field0C0C(CGObjPC* pPC)                         // +0xC0C
{
    return *(DWORD*)((BYTE*)pPC + 0xC0C);
}
// sub_5D0E80 (guild in eax; GS74): the level of the guild.
BYTE Guild_GetLevel(CGuildCommon* pGuild);
// sub_5B9E00 (manager in eax, player in ecx).
BOOL Manager_D6A98C_Sub5B9E00(CManager_D6A98C* pMgr, CGObjPC* pPC);
// CMsg_ReadStruct323_Either (buffer in eax, packet in esi): the 0x104-byte block of the packet.
void GuildMsg_ReadStruct323(BYTE* pBuffer, CMsg* pMsg);
// sub_5C7600 / sub_5C7690 / sub_5C7710 / sub_5C77D0 (manager, player; the block for 1): the
// guild manager operations 1-1, 1-2, 2-1, 2-2 of slot 306, their result code.
WORD GuildManager_Op11(CGuildManager* pMgr, CGObjPC* pPC, const BYTE* pBlock);
WORD GuildManager_Op12(CGuildManager* pMgr, CGObjPC* pPC);
WORD GuildManager_Op21(CGuildManager* pMgr, CGObjPC* pPC, const BYTE* pBlock);
WORD GuildManager_Op22(CGuildManager* pMgr, CGObjPC* pPC);
// sub_5C7CC0 (result in eax, out in ecx; the manager asserted): the result code to *pwResult.
void GuildManager_SetResult(CGuildManager* pMgr, WORD wResult, WORD* pwResult);
// sub_5C5730 (__stdcall; GS74): a guild state the siege items test.
BOOL Guild_Sub5C5730(CGuildCommon* pGuild);
// GuildMember_GetSiegeAuthority (member in eax; GS74).
class CGuildMember;
BYTE GuildMember_GetSiegeAuthority(CGuildMember* pMember);
// CGObjPC slot 360 (+0x5A0).
int GObjPC_Slot360(CGObjPC* pPC);
// sub_4959D0 (player in eax; GS22).
int GObjPC_Sub4959D0(CGObjPC* pPC);
// sub_44B4B0 (TypeID pointer): the TypeID of a summonable COS.
BOOL TypeID_Is44B4B0(const WORD* pwTypeID);
// sub_4EB2C0 (reference object in eax, player in ecx): the player may summon it (1) or the
// error code.
WORD GObjPC_CanSummonCOS(CGObjPC* pPC, const BYTE* pRefObj);
// Util_StrCmpNoCase (0x41C0B0, ShardManager\ShardData.h): 0 when equal.
int Util_StrCmpNoCase(const char* psz1, const char* psz2);

class CGuild;
class sDataStream;
class CGameObjIDAllocator;
struct GOBJ_PLACE;

// ---------------------------------------------------------------------------------------------
// Provided by GS24 (pending there: 0x4A00C0, 0x4A0380), GS26, GS31, GS35 .. GS42, GS63, GS76
// and the siege part (GS83 ..) for slot 307.

class CSiegeFortress;
class CGameWorldMgr;
struct RefSiegeFortress;
// sub_4A0380 (player in ebx; TypeID4 1): Params[0] / [1] and the descriptions of Params[2] / [3].
WORD GItemExpendable_UseResurrectScroll(CGObjPC* pPC, int nParam0, int nParam1,
                                        const std::string* pDesc2, const std::string* pDesc3);
// sub_4A00C0 (packet in eax, player in ebx; TypeID4 3): the return scroll.
WORD GItemExpendable_UseReturnScroll(CMsg* pMsg, CGObjPC* pPC, int nParam0, int nParam1);
// sub_4B16A0 (packet in ecx, string in esi; GS26): a string of the packet, cut to 0x80
// characters plus "..." when longer.
void Msg_ReadLimitedString(CMsg* pMsg, std::string* pStr);
// sub_4F0A00 (player in edi; GS36): 1 when the player may not send it (the 0x3405 answer).
int GObjPC_Sub4F0A00(CGObjPC* pPC, BYTE byKind);
// sub_5165F0 (player in eax; GS42): the object of the first entry of the target vector +0x1A8.
CGObj* GObjChar_GetFirstTarget(CGObjPC* pPC);
// sub_4EB3F0 (player in eax; GS35): FALSE while the DWORD +0x2180 is set; else sets it to 60.
BOOL GObjPC_StartSummonDelay(CGObjPC* pPC);
// sub_59F020 (ecx and the second argument: the object +0xC20 of the player; GS63): ends the
// skill state of the block +0xA30.
void GObjPC_Sub59F020(void* pObj, BYTE* pBlock, void* pObj2);
// sub_5F6C90 (manager in ecx; GS76): a game world kind of the position.
BOOL GameWorldMgr_Sub5F6C90(CGameWorldMgr* pMgr, DWORD dwWorldRegion);
// sub_62A520 (fortress in eax): the reference row of the fortress.
const RefSiegeFortress* SiegeFortress_GetRef(CSiegeFortress* pFortress);
// sub_620450 / sub_6203E0 (fortress in eax): the counts of the guards / of the barricades.
BYTE SiegeFortress_CountGuards(CSiegeFortress* pFortress);
BYTE SiegeFortress_CountBarricades(CSiegeFortress* pFortress);
// sub_62A3F0 (fortress in eax): the structure object of the spot ID, NULL without one.
CGObj* SiegeFortress_FindStruct(CSiegeFortress* pFortress, DWORD dwSpotID);
// sub_620270 (fortress in eax): TRUE when the guild may not ask for the upgrade.
BOOL SiegeFortress_Sub620270(CSiegeFortress* pFortress, DWORD dwGuildID);
// Initialize_13 (0x621ED0; fortress in ecx, position in eax): spawns a guard.
void SiegeFortress_SpawnGuard(CSiegeFortress* pFortress, const float* pPos, CGObjPC* pPC,
                              DWORD dwGuildID, DWORD dwRefObjID, DWORD dwMaxHP, DWORD dwRegion,
                              float fAngle, BYTE byLevel);
// Initialize_20 (0x6226B0; fortress in eax): builds the structure of the spot.
void SiegeFortress_BuildStruct(CSiegeFortress* pFortress, CGObjPC* pPC, DWORD dwGuildID,
                               DWORD dwSpotID, DWORD dwRefObjID, DWORD dwMaxHP);
// sub_4CED70 (GS31): a new request block (+4 set to 1); Initialize_23 (0x6228F0; fortress in
// eax): queues the request of the player.
BYTE* SiegeRequest_Alloc();
// CGObjChar slot 402 (+0x648): the spot ID of a fortress structure.
int GObjChar_Slot402(CGObj* pObj);
void SiegeFortress_AddRequest(CSiegeFortress* pFortress, CGObjPC* pPC, BYTE* pRequest,
                              int nZero);

// Provided by GS21 / GS24 / GS28 / GS36 / GS41 and the service items for slot 309.
class CGStorage;
class CGServiceItem;
// sub_491890 (GItem.h, GS21): one repair of the item is counted.
void GItem_UseRepairCount(CGItem* pItem);
// sub_4B84F0 (GStorageOP.h, GS28; storage in esi, item in ecx): the slot of the item from nFirst.
BYTE GStorage_FindItemSlotFrom(CGStorage* pStorage, CGItem* pItem, int nFirst);
// sub_49F590 (GS24, pending there; target in ecx, the rest pushed): the data stream item on the
// target (NULL: the owner); *pnUsed the used count.
WORD GItemExpendable_UseDataStreamItem(CGObj* pTarget, CGItemExpendable* pItem, int* pnUsed);
// DB_Update_CHAR (0x4EFE50, GS36; RefObjID in ebx): the model and scale of the player's
// character.
WORD DB_Update_CHAR(DWORD dwRefObjID, CGObjPC* pPC, BYTE byScale);
// CGObjPC slot 312 (+0x4E0): repairs the item of the inventory slot by nDelta; 1 on success.
int GObjPC_Slot312(CGObjPC* pPC, int nSlot, int nDelta);
// CGObjPC slot 375 (+0x5DC): the summoned COS object of the ID, NULL without one.
CGObj* GObjPC_Slot375(CGObjPC* pPC, DWORD dwCOSID);
// CGServiceItem slots 13 (+0x34) / 28 (+0x70): the end time of the service.
void GServiceItem_Slot13(CGServiceItem* pItem, int nValue);
int GServiceItem_Slot28(CGServiceItem* pItem);
// sub_655640 (end time in ecx, now pushed): the time left.
DWORD GServiceItem_GetRemain(int nEndTime, int nNow);

// Provided by GS35 .. GS41 (CGObjChar / CGObjPC) for slot 327.
// CGObjChar slots 270 (+0x438) / 271 (+0x43C).
int GObjChar_Slot270(CGObj* pObj);
int GObjChar_Slot271(CGObj* pObj);
// sub_4FC0C0 (the COS list +0x1CE8 of the player in edi, ID pushed): the summoned COS, NULL
// without one.
CGObj* GObjPC_FindCOS(BYTE* pCOSList, DWORD dwCOSID);

// Provided by GS35 .. GS41 (CGObjChar / CGObjPC), GS63, GS74 and the owner of 0xCC387C for
// slots 329 / 330.
// sub_4EA630 (player in eax): the alliance ID of the player's guild, 0 without.
DWORD GObjPC_GetAllianceID(CGObjPC* pPC);
// sub_5D0E90 (guild in eax): the alliance ID of the guild.
DWORD Guild_GetAllianceID(CGuild* pGuild);
// CGObjPC slot 336 (+0x540); CGObjChar slot 405 (+0x654).
int GObjPC_Slot336(CGObjPC* pPC);
int GObjChar_Slot405(CGObj* pObj);
// sub_59B840 (skill ID in edi, the rest pushed; GS63): the skill from the block +0xA30 on the
// target; FALSE when it cannot be used.
BOOL GObjChar_UseSiegeSkill(int nSkillID, BYTE* pBlockA30, DWORD dwTargetID);
// 0xCC387C slot 30 (+0x78): the line between the places is free.
BOOL GameObjIDAllocator_CanSee(CGameObjIDAllocator* pAlloc, GOBJ_PLACE* pFrom, GOBJ_PLACE* pTo,
                               int nZero);

// ---------------------------------------------------------------------------------------------
// The checks of the data stream items, for sub_49F590 (GS24).

class CDateTime;
// sub_49EF00 (pet in eax, item in edi): the minutes of rent the item adds (the stack count, at
// most the minutes left) to *pnMinutes; *pdtEnd moves on by them.
CDateTime* GItemExpendable_GetRentExtension(CGObj* pCOSObj, CGItem* pItem, int* pnMinutes,
                                            CDateTime* pdtEnd);
// sub_49EFC0 (pet in eax): 3 unless the pet has slot 271 and the item is a 3-3-13-15 with bit 1
// of Params[5]; otherwise 2 with at most two minutes of rent left, else 1.
WORD GItemExpendable_CheckRentTime(CGObj* pCOSObj, CGItem* pItem, const RefObjItem* pRef);
// sub_49F090 (__stdcall): the data streams of the item (BCS1 PSU1 BFI1 UIL1 UIU1 USU1 UQL1 USL1)
// allow its use on the target (NULL: the owner): 1, 0x1894 when it is in effect already, 2 / 3
// / 5 otherwise.
WORD __stdcall GItemExpendable_CheckDataStreams(CGItemExpendable* pItem, CGObj* pTarget);

// Provided by GS22 (GItemMonsterCapsule.h), GS34 .. GS36, GS59 and GS90 for them.
class CGameReferenceData;
struct RefSkill;
namespace Quest { class CQuestManager; }
const RefSkill* GameReferenceData_FindSkillByCodeName(CGameReferenceData* pRef,
                                                      const std::string& strCodeName);
// sub_411440 (set in eax): the set holds an entry of the kind for the ID.
BOOL GObjServiceSet_HasEntry(GOBJ_SERVICE_SET* pSet, BYTE byKind, int nID);
// sub_864AA0 (stream in eax): 1 for the BCS1 name INC_INVENTORY_SIZE, else asserted 0.
BYTE DataStream_GetBCSKind(const sDataStream* pStream);
// sub_650D40 (skill ID in eax, target in ebx): the target may take the skill.
BOOL GObjChar_CanTakeSkill(DWORD dwSkillID, CGObj* pTarget);
// sub_580900 (name in ecx, quest manager pushed): the quest of the name allows the use.
BOOL QuestManager_Sub580900(const char* pszName, Quest::CQuestManager* pMgr);
