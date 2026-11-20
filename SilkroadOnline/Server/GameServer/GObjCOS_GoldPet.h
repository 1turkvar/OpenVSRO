#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/ChunkAllocator.h"
#include "GameServer/GObjCOS_Pet.h"

// GObjCOS_GoldPet.cpp: the attack pet (TypeID 1-2-3, the factory's third COS pool): its hunger
// (HGP), its experience and level (it grows into the next reference object), its death and
// the experience of its attackers.

// ---------------------------------------------------------------------------------------------
// CGObjCOS_GoldPet (vftable 0xAF20AC, 403 slots; CBase part vftable_4 0xAF26FC): runtime class
// 0xADEAD4 ("CGObjCOS_GoldPet", 0x1E10 bytes, no factory, base CGObjCOS_Pet). Slot 349 is
// ReturnConst_1_4.

class CGObjCOS_GoldPet : public CGObjCOS_Pet
{
    BS_DECLARE_RUNTIME_CLASS(CGObjCOS_GoldPet)          // CBase slot 0 (0x4D48C0)

public:
    // CGObjCOS_GoldPet::ctor (0x4D5C20)
    CGObjCOS_GoldPet();
    // sub_4D5C80 (CBase slot 1 0x4D9420 in GS33's dump, the deleting destructor)
    virtual ~CGObjCOS_GoldPet();

    // sub_4D5CD0: the pet reset and no hunger.
    virtual void Reset();                                   // 0
    // 0x4D6370: the experience of the pet (nExp / nSkillExp as two DWORDs each).
    virtual BOOL OffsetExpPoint(int nArg1, DWORD dwValue, int nArg3, int nArg4, int nArg5,
                                int nArg6);                 // 92
    // 0x4D5E00: the hunger grows by the seconds; the HGP drops by whole points.
    virtual void Update(float fElapsed);                    // 211
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212 (0x4D5CF0)
    virtual void FreeToPool(CGObj** ppObj);                 // 213 (0x4D5BC0)
    // j_CGObjCOS_Pet::vf214 (0x4D6F30, folded with CGObjCOS_SilkPet's slot 214).
    virtual void Release();                                 // 214
    // 0x4D5D50: the level data; a hungry pet (below 30 %) gets the hunger penalty.
    virtual void PostInitialize();                          // 215
    // 0x4D6190: HP, HGP and the abnormal states (bit 1 cleared).
    virtual void WriteVitalInfo(BYTE byMode, CMsg* pMsg);   // 310
    // 0x4D6870: a dead pet loses experience to its killer.
    virtual void OnDeath(DWORD dwArg1);                     // 311
    // 0x4D6180: jumps to CGObjCOS_Pet::BackupDB.
    virtual void BackupDB(int nArg1, int nArg2, DWORD dwGameID); // 320
    virtual int CreateInventory(DWORD dwArg1) { return 1; } // 349 (ReturnConst_1_4)
    // 0x4D68C0: the experience of the attackers (a party shares its part); the attacker with
    // the most damage.
    virtual CGObjChar* vf399(DWORD dwArg1);                 // 399
    // 0x4D6DB0: CGObjCOS::SendOwnerState without bit 2.
    virtual void SendOwnerState(BYTE byMask);               // 402

    // sub_4D60A0 (pet in eax): the eight parameters of a hungry pet (mode 3, 50).
    void ApplyHungerPenalty();
    // sub_4D6210 (__stdcall): the level of the record; the pet becomes the reference object the
    // levels lead to (the owner mutates it), 0x3054 to the region, the relations (8).
    void LevelUp(BYTE byOldLevel, BYTE byNewLevel);
    // sub_4D6C80 (killer in ebx, pet in esi): the experience lost to a killer (a murderer's pet
    // and a monster take more).
    void LoseExpOnDeath(CGObjChar* pKiller);

    static CChunkAllocatorST<CGObjCOS_GoldPet> s_Pool;      // 0xCD37E0

public:
    float               m_fHungerLoss;      // +1E08 the HGP not taken yet
    DWORD               m_dw1E0C;           // +1E0C
};

C_ASSERT(FIELD_OFFSET(CGObjCOS_GoldPet, m_fHungerLoss) == 0x1E08);
C_ASSERT(sizeof(CGObjCOS_GoldPet) == 0x1E10);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjCOS_GoldPet.cpp calls.

// GS35 / GS36 (CGObjPC): the experience rate of the pets of a player (+0x2280);
// sub_4EFD10 (pet in eax, reference object in ebx, owner pushed): the pet becomes the
// reference object (1: done); sub_4EB6B0 (pet in ecx, killer in esi): the killer of a pet;
// sub_4EA230 (player in esi): the party value of the experience bonus (+0.03 for each above
// 1); slot 420 (+0x690): the experience of a kill for the player.
inline float GObjPC_GetPetExpRate(CGObjChar* pPC)
{
    return *(float*)((BYTE*)pPC + 0x2280);
}
WORD GObjPC_MutateCOS(CGObjCOS* pCOS, const BYTE* pRefObj, CGObjChar* pOwner);
void GObjPC_OnPetKilled(CGObjCOS* pPet, CGObjChar* pKiller);
int GObjPC_GetPartyExpCount(CGObjChar* pPC);
void GObjPC_GainKillExp(CGObjChar* pPC, CGObjChar* pVictim, DWORD dwDamage, float fRate,
                        int nArg4);
// GS67: sub_5BCA60 (party in edx, the top attacker in ecx; victim, damage, argument pushed):
// the experience of a party.
void Party_ShareKillExp(BYTE* pParty, CGObjChar* pTopAttacker, CGObjChar* pVictim,
                        DWORD dwDamage, DWORD dwArg);
