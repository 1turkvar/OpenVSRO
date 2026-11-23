#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/TJ_PenaltyKeeper.h"
#include "SR_GameServer/BuffCharacterStatus.h"

class CMsg;

struct STORAGE_UPDATE;

// GObjCOS_Pet.cpp: the base of the pets (the attack pet, CGObjCOS_GoldPet, and the pick-up
// pet, CGObjCOS_SilkPet): the name of the record, the timed jobs of the pet, the pick-up of an
// item and the use of an item from the owner's inventory.

// ---------------------------------------------------------------------------------------------
// CTimedJobManagerForPet (vftable 0xB05480, 0x124 bytes, CGObjCOS_Pet +0x1CE4): the timed jobs
// of a pet. The destructor comes with chunk 95; Clear, Update, CollectUpdateQueries and
// OnJobInserted are CTimedJobManager's (TimedJob.h). The owner (m_pOwner) is the pet; the log
// and message slots go to the pet's owner (CGObjCOS +0x1CD8) and do nothing without one.

class CTimedJobManagerForPet : public CTimedJobManager
{
public:
    // CTimedJobManagerForPet::ctor (0x6603A0, __stdcall): the base, then the vftable.
    CTimedJobManagerForPet();
    // sub_660420 (deleting vf00 0x660400; chunk 95)
    virtual ~CTimedJobManagerForPet();

    // CTimedJobManagerForPet::vf01 (0x660470): category 0 a CTJ_SkillKeeperForPet when the pet
    // can take the skill of the job ID (CTJ_SkillKeeper::CanEngage), category 5 a
    // CTJ_CompositeItemKeeperForPet (both from their pools through the ICF thunks 0x65FE60 /
    // 0x65FF60); any other category asserts and is logged (CP949 "unknown TimedJob"). NULL on
    // failure.
    virtual CTimedJob* CreateJob(BYTE byCategory, int nJobID);              // 1
    // CTimedJobManagerForPet::vf02 (0x6604D0): a new record of instance table 0x12
    // (_TimedJobForPet; a short table vector asserts and passes NULL).
    virtual void* CreateRecord();                                           // 2
    // CTimedJobManagerForPet::vf03 (ICF thunk 0x660700 to 0x463330): an AQ_TimedJobForPet
    // from its pool (CGameAQJobT::Alloc).
    virtual AQ_TimedJob* CreateInsertJob();                                 // 3
    // Slot 4 (DB_Delete_TIMEDJOBFORPET, chunk 110)
    virtual BYTE DeleteJobRecord(CTimedJob* pJob);                          // 4
    // CTimedJobManagerForPet::vf05 (0x660660) / vf06 (0x6606C0): the logs of the pet's owner
    // (g_pLogBuilder asserted). vf05's eax: the owner or LogItem's leftover (nobody reads it).
    virtual void LogItem(BYTE byOperation, BYTE byFrom, BYTE byTo, DWORD dw64, int n68,
                         CGObjChar* pOther, CGItem* pItem, const void* pParam); // 5
    virtual void LogChar(BYTE byOperation, DWORD dw10, DWORD dw14, const char* pszDesc); // 6
    // CTimedJobManagerForPet::vf07 (0x660620) / vf08 (0x660640): the owner's slots 158 / 159;
    // vf07 NULL without the owner (vf08's eax is the pet or the owner's result).
    virtual CMsg* AllocMsg(WORD wOpcode);                                   // 7
    virtual void SendMsg(CMsg* pMsg);                                       // 8
    // CTimedJobManagerForPet::vf09 (0x660710): GameDBJob_Post of the job (nArg2 pushed); FALSE
    // without the owner.
    virtual BOOL PostInsertJob(AQ_TimedJob* pJob, int nArg2);               // 9
};

C_ASSERT(sizeof(CTimedJobManagerForPet) == 0x124);

// ---------------------------------------------------------------------------------------------
// CBuffCharacterStatusForPet (vftable 0xB05460, 7 slots, 0x14 bytes; ctor 0x660120, dtor
// 0x6601A0, both inline): the character status buff of a pet's composite job. A record with
// Data2 1 is the inventory extension of the pet: Data3 slots are added at the start and taken
// off at the end. Slots 2 / 3 are CBuffCharacterStatus's. Chunk 76.

class CBuffCharacterStatusForPet : public CBuffCharacterStatus
{
public:
    CBuffCharacterStatusForPet() {}
    virtual ~CBuffCharacterStatusForPet() {}                                // 0

    // CBuffCharacterStatusForPet::vf01 (0x6601F0): CBuffCharacterStatus's slot 1; for Data2 1
    // the pet's inventory size grows by Data3 (CGStorage::SetSize) and the pet's timed job
    // manager (slot 374) sends 0x30C9 {the pet's game ID, 2, the new size, then the new slots
    // through g_PCDataStream (WriteRangeToPCData from the old size)}. eax: the base's or
    // Data2 - 1, else the send's leftover (0 here; the callers ignore it).
    virtual int Slot01();                                                   // 1
    // CBuffCharacterStatusForPet::vf04 (0x660300): CBuffCharacterStatus's slot 4; for Data2 1
    // the size goes down by Data3 (not below 0); a size not above Data3 asserts. The caller
    // ignores eax.
    virtual int Slot04();                                                   // 4
    // CBuffCharacterStatusForPet::vf05 (0x660360): CTimedJob::BuildPetInsertQuery of the job.
    virtual BOOL BuildInsertQuery(std::string* pstrQuery);                  // 5
    // CBuffCharacterStatusForPet::vf06 (0x660380): Provided by chunk 110.
    virtual BOOL BuildDeleteQuery(std::string* pstrQuery);                  // 6
};

C_ASSERT(sizeof(CBuffCharacterStatusForPet) == 0x14);

// sub_4D4B80 (pet in eax; sub_467100): CGObjCOS::GetHGP, the HGP of the record (WORD +0x68),
// declared in LogBuilder.h.


// ---------------------------------------------------------------------------------------------
// Provided by chunk 87 (the classes CTJ_SkillKeeperForPet / CTJ_CompositeItemKeeperForPet and
// their pools): sub_6608C0 / sub_660B00, CChunkAllocatorST<T>::Alloc of the two pools (no
// in-use byte, no reset), reached from CreateJob through the ICF thunks 0x65FE60 / 0x65FF60.
CTimedJob* TJ_SkillKeeperForPet_PoolAlloc();
CTimedJob* TJ_CompositeItemKeeperForPet_PoolAlloc();

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjCOS_Pet.cpp calls.

// sub_4D8BF0 (CGObjCOS_Pet::vf386, CGObjPC::vf386): Msg_ReadStorageUpdate, GObjPC.h.

// sub_50FA50 (update in edi; CGObjPC::vf386, sub_4F0C90): the storage updater job of the
// update; 1 when it is posted (GObjPC_StorageOp.cpp).
WORD StorageUpdate_Post(STORAGE_UPDATE* pUpdate);

// GS67: sub_5BDC80 (update in eax, party pushed): the pick-up message of a party member.
void Party_NotifyPickedItem(STORAGE_UPDATE* pUpdate, BYTE* pParty);

// GS35 / GS36: sub_4FC320 (a pet of the player that can take the item):
// CGObjPC_COSManager::FindSilkPet.
// The party of a player: CGObjPC::GetParty (GObjPC.h).
