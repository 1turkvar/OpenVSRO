#pragma once

#include <string>

#include "SR_GameServer/AQBase.h"
#include "SR_GameServer/GObj.h"

class CDBRecord;
class CGItem;

// AQ_AvatarSpecial (vftable 0xAE1144, 0x54 bytes): writes the changed columns of a record of a
// player's item (CGItemEquip slot 325, CGItemExpendable slot 309) as one UPDATE statement.
class AQ_AvatarSpecial : public CGameAQJobT<AQ_AvatarSpecial>
{
public:
    // AQ_AvatarSpecial::ctor (0x439400)
    AQ_AvatarSpecial();
    // AQ_AvatarSpecial::dtor (0x439480, deleting vf00 0x439df0)
    virtual ~AQ_AvatarSpecial();                                            // 0

    // AQ_AvatarSpecial::vf02 (0x439500)
    virtual void ReleaseId();                                               // 2
    // sub_4395C0 (shared with AQ_MutatedItem slot 6): runs the statement on the shard
    // database.
    virtual bool Execute();                                                 // 6
    // sub_44E310 / sub_44E340 (shared with AQ_WhisperBlockingJob): the player of the JID gets
    // the answer (slot 373). Always true.
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    // AQ_AvatarSpecial::vf09 (0x439640): the player is busy (slot 342 with 1).
    virtual void OnPost();                                                  // 9
    // sub_44E390 (shared with AQ_TimedJob, AQ_TimedJobForPet, AQ_WhisperBlockingJob): the
    // player of the JID is free again (slot 342 with 0).
    virtual void OnUnpost();                                                // 10

    // sub_439520 (job in eax, __stdcall): the owner task, the UPDATE of the record (all dirty
    // groups), the values; FALSE (only the owner set) when there is nothing to update.
    BOOL Init(DWORD dwJID, CDBRecord* pRecord, DWORD dw2C, CGItem* pItem);
    // sub_439670 (job in eax; DB_Insert_Skill): slot 1 of the item, 0 without one.
    DWORD GetItemRefObjID();
    // sub_439690 (job in eax; sub_468F00): slot 319 of the item, 0 without one.
    __int64 GetItemSerial();

private:
    // sub_439590 (job in edi): the UPDATE text of the record; FALSE when it cannot be built or
    // is empty.
    BOOL BuildQuery(CDBRecord* pRecord);

public:
    BYTE            m_byOp;         // +28 0x10 after Init
    BYTE            m_ab29[3];      // +29
    DWORD           m_dw2C;         // +2C
    DWORD           m_dwJID;        // +30 the player
    std::string     m_strQuery;     // +34
    CGItem*         m_pItem;        // +50
};

C_ASSERT(FIELD_OFFSET(AQ_AvatarSpecial, m_byOp) == 0x28);
C_ASSERT(FIELD_OFFSET(AQ_AvatarSpecial, m_dwJID) == 0x30);
C_ASSERT(FIELD_OFFSET(AQ_AvatarSpecial, m_strQuery) == 0x34);
C_ASSERT(FIELD_OFFSET(AQ_AvatarSpecial, m_pItem) == 0x50);
C_ASSERT(sizeof(AQ_AvatarSpecial) == 0x54);

AQ_JOB_POOL_DECL(AQ_AvatarSpecial);

// ---------------------------------------------------------------------------------------------
// Provided by the item part (CGItem): the virtual slots the job calls.

// slot 1 (+0x04)
inline DWORD GItem_GetRefObjID(CGItem* pItem)
{
    return GObj_Cast(pItem)->GetRefObjID();
}
__int64 GItem_GetSerial(CGItem* pItem);                                 // slot 319 (+0x4FC)
