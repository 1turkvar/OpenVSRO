#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/TJ_PenaltyKeeper.h"

class CMsg;

struct STORAGE_UPDATE;

// GObjCOS_Pet.cpp: the base of the pets (the attack pet, CGObjCOS_GoldPet, and the pick-up
// pet, CGObjCOS_SilkPet): the name of the record, the timed jobs of the pet, the pick-up of an
// item and the use of an item from the owner's inventory.

// ---------------------------------------------------------------------------------------------
// CTimedJobManagerForPet (vftable 0xB05480, 0x124 bytes, CGObjCOS_Pet +0x1CE4): the timed jobs
// of a pet. The constructor, the destructor and the slots come with chunk 59 / 83; Clear,
// Update, CollectUpdateQueries and OnJobInserted are CTimedJobManager's (TimedJob.h).

class CTimedJobManagerForPet : public CTimedJobManager
{
public:
    // CTimedJobManagerForPet::ctor (0x6603A0, __stdcall)
    CTimedJobManagerForPet();
    // sub_660420 (deleting vf00 0x660400)
    virtual ~CTimedJobManagerForPet();

    // Slots 1 .. 9 (0x660470 .. 0x660710).
    virtual CTimedJob* CreateJob(BYTE byCategory, int nJobID);              // 1
    virtual void* CreateRecord();                                           // 2
    virtual AQ_TimedJob* CreateInsertJob();                                 // 3
    virtual BYTE DeleteJobRecord(CTimedJob* pJob);                          // 4
    virtual void OnJobEvent(int nEvent, int nArg1, int nArg2, int nArg3, int nValue); // 5
    virtual void Slot06();                                                  // 6
    virtual CMsg* AllocMsg(WORD wOpcode);                                   // 7
    virtual void SendMsg(CMsg* pMsg);                                       // 8
    virtual BOOL PostInsertJob(AQ_TimedJob* pJob, int nArg2);               // 9
};

C_ASSERT(sizeof(CTimedJobManagerForPet) == 0x124);

// sub_4D4B80 (pet in eax; sub_467100): GObjCOS_GetHGP, the HGP of the record (WORD +0x68),
// declared in LogBuilder.h.


// sub_4D4840 (party in eax; sub_4D5510, sub_525DC0): the member list of the party (+0x20, a
// std::list of member pointers) is turned by one: the first member goes to the end; its DWORD
// +4 (the JID) is returned, 0 for an empty list.
DWORD Party_RotateMembers(BYTE* pParty);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjCOS_Pet.cpp calls.

// sub_4D8BF0 (CGObjCOS_Pet::vf386, CGObjPC::vf386): Msg_ReadStorageUpdate, GObjPC.h.

// sub_50FA50 (update in edi; CGObjPC::vf386, sub_4F0C90): the storage updater job of the
// update; 1 when it is posted (GObjPC_StorageOp.cpp).
WORD StorageUpdate_Post(STORAGE_UPDATE* pUpdate);

// GS67: sub_5BDC80 (update in eax, party pushed): the pick-up message of a party member.
void Party_NotifyPickedItem(STORAGE_UPDATE* pUpdate, BYTE* pParty);

// GS35 / GS36: sub_4FC320 (the COS list of a player +0x1CE8 in eax): a pet of the player that
// can take the item, NULL without one.
CGObjCOS* GObjPC_FindPickupPet(BYTE* pCOSList);
// The party of a player: GObjPC_GetParty (GObjPC.h).
