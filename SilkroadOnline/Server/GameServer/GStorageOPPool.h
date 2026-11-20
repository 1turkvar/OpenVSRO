#pragma once

#include "BSLib/BSDebug.h"
#include "BSLib/ChunkAllocator.h"
#include "ServerFramework/LogQueue.h"
#include "ServerCommon/RefDataObj.h"
#include "GameServer/GObj.h"
#include "GameServer/GStorageOP.h"

// The shape the derived storage operations (GStorageOP.cpp) share: an in-use flag of their own
// at +08 (beside the base's at +04, 0x0C bytes) and a pool of 500 objects. The pool is a static
// member with a dynamic initializer, an atexit destructor and the CQue destructor of the class
// (sub_4BC8B0 / sub_4BC970 / sub_4BCA70 for CGPCInventoryOP, the same three for the others).
#define GSTORAGEOP_DECLARE_POOL(Class)                                                          \
public:                                                                                         \
    virtual void Release();                                                 /* 44 */            \
                                                                                                \
public:                                                                                         \
    bool    m_bInUse;   /* +08 */                                                               \
                                                                                                \
    static CChunkAllocatorST<Class> s_Pool;

// Slot 44: back to the pool; a second release is logged and asserted.
#define GSTORAGEOP_IMPLEMENT_POOL(Class)                                                        \
    CChunkAllocatorST<Class> Class::s_Pool(NULL, 0, 500, #Class);                               \
                                                                                                \
    void Class::Release()                                                                       \
    {                                                                                           \
        if (m_bInUse)                                                                           \
        {                                                                                       \
            m_bInUse = false;                                                                   \
            s_Pool.Free(this);                                                                  \
        }                                                                                       \
        else                                                                                    \
        {                                                                                       \
            LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",        \
                      #Class);                                                                  \
            BSAssertFail();                                                                     \
        }                                                                                       \
    }

// sub_4BC070 (slot 27 of CGPCInventoryOP, CGChestOP and CGGuildChestOP; one body in the
// binary): a specialty good (slot 22) cannot be stored.
inline BOOL GStorageOP_CanStoreNonSpecialty(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsSpecialty() == 0;
}

// The equipment slots of the inventory (0 .. 12) and the avatar slots (0 .. 4).
enum
{
    GSTORAGEOP_EQUIP_SLOTS = 13,
    GSTORAGEOP_AVATAR_SLOTS = 5
};

// ---------------------------------------------------------------------------------------------
// Provided by later parts: the calls of the derived operations into the item, parameter and
// player code (calling conventions of the binary noted).

class CGObjPC;
class CGItemEquip;
class PCData;

// GS22 (CGItemEquip)
// sub_495CA0 (item in ecx, byExtra in al): CGItemEquip::UpdateStats.
void GItemEquip_UpdateStats(CGItem* pItem, BYTE byExtra);
// RemoveParamKeeperItemEntry (0x497830, __stdcall)
BOOL RemoveParamKeeperItemEntry(CGItemEquip* pItem, CGObjPC* pPC);
// sub_4992E0 (item in ebx, manager in eax)
WORD GItemEquip_ApplyItemAbility(CGItemEquip* pItem, void* pAbilityMgr, int nType, int nOp);
// NoOp_2 (0x498050, item in ecx)
void GItemEquip_DetachOptLevelBonus(CGItemEquip* pItem, WORD* pwResult);
// sub_498610 (item in eax): an avatar item is still usable.
BOOL GItem_498610(CGItem* pItem);
// +1E0 of CGItemEquip (sub_492680 after slot 212).
inline DWORD& GItemEquip_Field1E0(CGItem* pItem)
{
    return *(DWORD*)((BYTE*)pItem + 0x1E0);
}

// GS21 (CGItem)
// sub_492680 (item in eax)
int GItem_492680(CGItem* pItem);
// slot 317 (+0x4F4): 0x180E when the item cannot be equipped at the slot of the owner.
WORD GItem_CanBeEquipedAt(CGItem* pItem, CGObj* pOwner, int nSlot);
// slot 323 (+0x50C)
BOOL GItem_Slot323(CGItem* pItem);

// GS27
// sub_4B3660 (__stdcall): CParamKeeper::RemoveFromAllAndNotify of the keeper (+0x1EC of the
// player), the item is the key.
void ParamKeeper_RemoveFromAllAndNotify(void* pKeeper, DWORD dwKey);
// sub_4B7CF0 (item in eax): CGStorage::IsMovableItem.
BOOL GStorage_IsMovableItem(CGItem* pItem);
// sub_4B7F10 (storage in esi, slot pushed): CGStorage::PopItem.
CGItem* GStorage_PopItem(CGStorage* pStorage, int nSlot);

// GS25 / the player part: owner slots 314 (+0x4E8) and 334 (+0x538).
void GObjChar_Slot314(CGObj* pOwner);
void GObjChar_Slot334(CGObj* pOwner);

// The parameter / ability part
// RemoveParamKeeperItemEntry_2 (item in eax, owner and nMode pushed)
void RemoveParamKeeperItemEntry_2(CGItem* pItem, CGObj* pOwner, int nMode);
// sub_4E3760 (item in eax, owner pushed)
void GItem_4E3760(CGItem* pItem, CGObj* pOwner);
// sub_59DEB0 (item in eax, the block +0xA30 of the player in ecx)
void GObjPC_59DEB0(void* pBlock, CGItem* pItem);

// CharData.cpp: sub_4316F0 (PCData_ApplyItemEntry).
BOOL PCData_ApplyItemEntry(PCData* pData, CGItem* pItem);

// ---------------------------------------------------------------------------------------------
// The loops CGPCInventoryOP (slots 0 .. 12) and CGAvatarInventoryOP (slots 0 .. 4) share.

// Slot 31 (CGPCInventoryOP 0x4BB3E0: equipment; CGAvatarInventoryOP 0x4BBCD0: item slots 277 or
// 284): with nMode 1 the entries of the items leave the parameter keeper first; the items for
// which sub_492680 is 1 are attached to the owner again.
inline void GStorageOP_RefreshEquipParamEntry(CGStorage* pStorage, DWORD dwMode, int nSlots,
                                              bool bAvatar)
{
    CGObj* pOwner = GStorage_GetOwner(pStorage);
    if (!pOwner)
        return;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = 0; i < nSlots; ++i)
    {
        CGItem* pItem = vecSlots.at(i);
        if (!pItem)
            continue;
        CGObj* pObj = GObj_Cast(pItem);
        if (bAvatar ? !(pObj->vf277() || pObj->vf284()) : !pObj->IsEquip())
            continue;
        if (dwMode == 1)
            RemoveParamKeeperItemEntry_2(pItem, pOwner, 0);
        if (GItem_492680(pItem) == 1)
            GItem_4E3760(pItem, pOwner);
    }
}

// Slot 43 (CGPCInventoryOP 0x4BB730, CGAvatarInventoryOP 0x4BBE60): an equipped rent item whose
// state (+1E0) leaves 1 is taken off the parameter keeper and gets the new state; the owner is
// refreshed (slots 314 and 334) when one changed.
inline void GStorageOP_UpdateRentItems(CGStorage* pStorage, int nSlots)
{
    CGObj* pOwner = GStorage_GetOwner(pStorage);
    BOOL bChanged = 0;
    if (!pOwner)
        return;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = 0; i < nSlots; ++i)
    {
        CGItem* pItem = vecSlots.at(i);
        if (!pItem || GObj_Cast(pItem)->IsEquip() != 1)
            continue;
        int nState = GItem_492680(pItem);
        if (GItemEquip_Field1E0(pItem) == 1 && nState != 1)
        {
            bChanged = 1;
            RemoveParamKeeperItemEntry_2(pItem, pOwner, 1);
            GItemEquip_Field1E0(pItem) = nState;
        }
    }
    if (bChanged == 1)
    {
        GObjChar_Slot314(pOwner);
        GObjChar_Slot334(pOwner);
    }
}

// The integrity logs of slots 33 / 34: owner name, slot, item code name (taken first).
inline void GStorageOP_LogIntegrity(const char* pszFormat, const char* pszItem, int nSlot,
                                    CGObj* pOwner)
{
    LogPrintf(0x2000000, pszFormat, pOwner->GetCharName(), nSlot, pszItem);
}

// Slot 39 (CGPCInventoryOP 0x4BB580 from the bag slot 13, CGChestOP 0x4BBF50 from slot 0): the
// storage items (TypeID 3-2-3-1) from nFirst on hand their entries to the PCData; 0 when one
// fails, 0 (asserted) when the storage has fewer than nFirst slots.
inline BOOL GStorageOP_AttachLinkedStorages(CGStorage* pStorage, PCData* pData, int nFirst)
{
    int nCount = GStorage_GetSlotCount(pStorage);
    if (nCount < nFirst)
    {
        BSAssertFail();
        return 0;
    }
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = nFirst; i < nCount; ++i)
    {
        if (!vecSlots.at(i))
            continue;
        WORD wTypeID;
        if (RefTypeID_Is(*GObj_Cast(vecSlots.at(i))->GetTID(&wTypeID), 0, 3, 2, 3, 1) &&
            !PCData_ApplyItemEntry(pData, vecSlots.at(i)))
            return 0;
    }
    return 1;
}
