#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/TimedJob.h"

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

// ---------------------------------------------------------------------------------------------
// CGObjCOS_Pet (vftable 0xAF1A4C, 403 slots; CBase part vftable_4 0xAF209C): runtime class
// 0xADEAC0 ("CGObjCOS_Pet", 0x1E08 bytes, no factory, base CGObjCOS). There is no pool of this
// class: the factory makes gold pets and silk pets. Slot 227 is nullsub_2, slot 311 nullsub_4,
// slot 402 nullsub_4.

class CGObjCOS_Pet : public CGObjCOS
{
    BS_DECLARE_RUNTIME_CLASS(CGObjCOS_Pet)              // CBase slot 0 (0x4D48B0)

public:
    // CGObjCOS_Pet::ctor (0x4D48E0, __stdcall)
    CGObjCOS_Pet();
    // sub_4D4970 (CBase slot 1 0x4D9430, the deleting destructor)
    virtual ~CGObjCOS_Pet();

    // sub_4D49E0: the COS reset and no level data.
    virtual void Reset();                                   // 0
    // 0x4D4A50: the JID of the owner (asserted).
    virtual DWORD GetJID();                                 // 2
    // 0x4D4820: the name of the record.
    virtual const char* GetCharName();                      // 59
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212 (0x4D4B10)
    virtual void Release();                                 // 214 (0x4D4A00)
    virtual void WriteAvailableInteractions(DWORD dwArg1, CMsg* pMsg) {} // 227 (nullsub_2)
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294 (0x4D4B90)
    virtual int DieDefault();                               // 306 GS45 (0x529F70)
    virtual int DieInSiege();                               // 307 GS45 (0x52D120)
    virtual void OnDeath(DWORD dwArg1) {}                   // 311 (nullsub_4)
    virtual void BackupDB(int nArg1, int nArg2, DWORD dwGameID); // 320 (0x4D4A70)
    virtual void OnTick1s();                                // 364 (0x4D4A30)
    virtual void OnAsyncQueryResult(DWORD dwArg1, DWORD dwArg2); // 373 (0x4D4AB0)
    // 0x4D4810: the timed job manager of the pet (the GOBJ_SERVICE_SET of OpenMarket.h).
    virtual int vf374();                                    // 374
    // 0x4D4F60: the pick-up of an item (operation 0x11 of the storage update in the message).
    virtual void StorageOperation(DWORD dwArg1);            // 386
    // 0x4D4EE0: an item the pet may pick up (1), a speciality good (0x18B1) or the check result.
    virtual WORD CheckPickItem(DWORD dwArg1);               // 387
    virtual int OnTownGuardCreated();                       // 391 (0x4D4A20)
    // 0x4D57B0: an item of the owner's inventory used for the pet.
    virtual void UseItem(CMsg* pMsg);                       // 400
    virtual void SendOwnerState(BYTE byMask) {}             // 402 (nullsub_4)

    // sub_4D5510 (item in eax; pet, update pushed): who gets a picked item: the owner, or a
    // party member in range when the party shares the items (or a pet of that member).
    WORD SelectPickReceiver(CGItem* pItem, STORAGE_UPDATE* pUpdate);

public:
    const BYTE*             m_pLevelData;       // +1CE0 the level data of the gold pet's level
    CTimedJobManagerForPet  m_TimedJobMgr;      // +1CE4
};

C_ASSERT(FIELD_OFFSET(CGObjCOS_Pet, m_pLevelData) == 0x1CE0);
C_ASSERT(FIELD_OFFSET(CGObjCOS_Pet, m_TimedJobMgr) == 0x1CE4);
C_ASSERT(sizeof(CGObjCOS_Pet) == 0x1E08);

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
