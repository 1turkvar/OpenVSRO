#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/GObjStruct.h"

// GObjEventZone.cpp: CGObjEventZone, an event zone of the world (TypeID 4-2; the object factory
// takes it from GObjPool_New4_2).

// ---------------------------------------------------------------------------------------------
// CGObjEventZone (vftable 0xAF7534, 308 slots; CBase at +4 with vftable 0xAF7A08, CGObj's
// GetRuntimeClass and the deleting destructor 0x52EB10; 0x18C bytes): the zone reference of the
// spawn (+0x184, its DWORD +0 the zone ID) and the state (+0x188: 1 closed, 2 open). Pool
// s_Pool (0xCD7D30, 500 per block, "CGObjEventZone"; ctor sub_52DEC0, exit sub_52DF90).

class CGObjEventZone : public CGObjStruct
{
public:
    // CGObjEventZone::ctor (0x52DC20)
    CGObjEventZone();
    // sub_52DC90
    virtual ~CGObjEventZone();

    virtual void Reset();                                   // 0 (0x52DD00)
    // 172 (0x52DD90): CGObjStruct's; a failure is asserted.
    virtual BOOL EnterWorld(DWORD dwWorldRegion, GOBJ_PLACE place, GOBJ_PLACE place2, float f,
                            DWORD dwFlag);
    // 212 (0x52DD40): dwArg5 is the zone reference (asserted when NULL).
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);
    virtual void FreeToPool(CGObj** ppObj);                 // 213 (0x52DBC0)
    virtual void Release();                                 // 214 (0x52DD20)
    virtual int GetEventZoneID();                           // 233 (0x52DEB0)
    // 294 (0x52DE20): CGObjStruct's, the zone ID and the state.
    virtual void WriteToStream(CByteStream* pStream, int nMode);
    // 306 (0x52DE60): 1 / 2 is slot 298 with 0 / 1 (another state is asserted); the result of
    // slot 298 or of the assert.
    virtual int SetZoneState(int nState);
    virtual int GetZoneState();                             // 307 (0x52DEA0)

    static CChunkAllocatorST<CGObjEventZone> s_Pool;        // 0xCD7D30

public:
    const DWORD*        m_pZoneRef;         // +184 the zone reference (+0 the ID)
    int                 m_nState;           // +188 1 after the reset
};

C_ASSERT(FIELD_OFFSET(CGObjEventZone, m_pZoneRef) == 0x184);
C_ASSERT(sizeof(CGObjEventZone) == 0x18C);
