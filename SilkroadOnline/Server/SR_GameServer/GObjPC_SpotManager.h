#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>

#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/GObj.h"                    // GOBJ_PLACE

class CByteStream;
class CGObjPC;
class CMsg;

// GObjPC_SpotManager.cpp: the spots of a player (CGObjPC::m_SpotManager, +0x1DE8): places or
// objects a quest marks for the client (0x30D6 adds one, 0x30D7 removes one). The ID of a spot
// is the address of its pooled sSpot. The free functions are declared where their callers have
// them (GObjPC_Calls.h, GObjPCProvidedA.h, GObjPC_Stream.h).

// sSpot (vftable 0xAFA704, 1 slot, 0x2C bytes): one spot.
struct sSpot
{
    // Inlined in the pool's block constructor (AllocItemBlock 0x57A270): the place is zeroed
    // except the WORD +0x12 (GOBJ_PLACE::w0A).
    sSpot()
    {
        m_Place.dw00 = 0;
        m_Place.dw04 = 0;
        m_Place.wRegionID = 0;
        m_Place.x = 0.0f;
        m_Place.y = 0.0f;
        m_Place.z = 0.0f;
    }

    // sSpot::vf00 (0x5796C0): back to the pool (nothing reset); logged and asserted when it is
    // there already.
    virtual void Release();                                                 // 0

    void ResetForPool()
    {
    }

    BYTE        m_bInUse;           // +04
    BYTE        m_byKind;           // +05 1 a position, 2 an object (0x82 with the flag); bit 1
                                    //     sends m_dwObjID
    GOBJ_PLACE  m_Place;            // +08
    DWORD       m_dwObjID;          // +20 the object of an object spot
    DWORD       m_dwQuestID;        // +24 (UnregisterSpotByQuest)
    BYTE        m_by28;             // +28

    // "sSpot" (initializer 0x579BA0, AllocItemBlock 0x57A270).
    static CChunkAllocatorST<sSpot> s_Pool;
};

C_ASSERT(FIELD_OFFSET(sSpot, m_byKind) == 0x05);
C_ASSERT(FIELD_OFFSET(sSpot, m_Place) == 0x08);
C_ASSERT(FIELD_OFFSET(sSpot, m_dwObjID) == 0x20);
C_ASSERT(FIELD_OFFSET(sSpot, m_dwQuestID) == 0x24);
C_ASSERT(FIELD_OFFSET(sSpot, m_by28) == 0x28);
C_ASSERT(sizeof(sSpot) == 0x2C);

// The pool getter (sub_579690, in use = 1) and release (sub_5796A0, the pointer in esi; *pp =
// NULL).
sSpot* Spot_New();
void Spot_Delete(sSpot** pp);

// CGObjPC_SpotManager (vftable 0xAFA70C, 1 slot, 0x14 bytes).
class CGObjPC_SpotManager
{
public:
    typedef std::list<sSpot*> SpotList;

    // sub_5796F0 (__stdcall): the list; the owner is set later (SetOwner).
    CGObjPC_SpotManager();
    // CGObjPC_SpotManager::dtor (0x579770; scalar deleting 0x579750): the list nodes freed, the
    // spots are not given back.
    virtual ~CGObjPC_SpotManager();                                         // 0

    // CGObjPC::SetField_0x10 (0x5797D0, manager in eax, owner in ecx; CGObjPC::vf212): returns
    // the manager.
    CGObjPC_SpotManager* SetOwner(CGObjPC* pOwner)
    {
        m_pOwner = pOwner;
        return this;
    }

    SpotList    m_listSpot;         // +04
    CGObjPC*    m_pOwner;           // +10 not set by the constructor; NULL after Clear
};

C_ASSERT(sizeof(std::list<sSpot*>) == 0x0C);
C_ASSERT(FIELD_OFFSET(CGObjPC_SpotManager, m_listSpot) == 0x04);
C_ASSERT(FIELD_OFFSET(CGObjPC_SpotManager, m_pOwner) == 0x10);
C_ASSERT(sizeof(CGObjPC_SpotManager) == 0x14);

// sub_57A7C0 (spot in eax, message in edi): ID, kind, +28, region, the position as three ints,
// the object ID when bit 1 of the kind is set.
void Spot_WriteToMsg(const sSpot* pSpot, CMsg* pMsg);
// sub_57A860 (spot in edi, stream pushed): the same into a stream; returns the stream.
CByteStream* Spot_WriteToStream(const sSpot* pSpot, CByteStream* pStream);
