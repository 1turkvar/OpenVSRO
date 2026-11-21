#include "GameServer/GObjEventZone.h"

#include "BSLib/BSDebug.h"
#include "ServerCommon/ByteStream.h"
#include "GameServer/GObjFactory.h"
#include "GameServer/GObjPoolT.h"

// Pool 0xCD7D30 (ctor sub_52DEC0, exit function sub_52DF90, CQue_CGObjEventZone 0xAF7A14).
CChunkAllocatorST<CGObjEventZone> CGObjEventZone::s_Pool(NULL, 0, 500, "CGObjEventZone");

// sub_52DB80: the getter of the object factory (TypeID 4-2).
CGObj* GObjPool_New4_2()
{
    return GObjPool_New(CGObjEventZone::s_Pool);
}

CGObjEventZone::CGObjEventZone()
    : m_pZoneRef(NULL), m_nState(1)
{
}

CGObjEventZone::~CGObjEventZone()
{
    m_pZoneRef = NULL;
    m_nState = 1;
}

void CGObjEventZone::Reset()
{
    CGObjStruct::Reset();
    m_pZoneRef = NULL;
    m_nState = 1;
}

void CGObjEventZone::Release()
{
    CGObjStruct::Release();
    m_pZoneRef = NULL;
    m_nState = 1;
}

void CGObjEventZone::FreeToPool(CGObj** ppObj)
{
    GObjPool_Delete(s_Pool, ppObj, "CGObjEventZone");
}

BOOL CGObjEventZone::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                                DWORD dwArg4, DWORD dwArg5)
{
    if (!CGObjStruct::Initialize(dwWorldLayer, dwGameID, pRecord, dwArg4, dwArg5))
        return 0;
    m_nState = 1;
    m_pZoneRef = (const DWORD*)dwArg5;
    if (dwArg5)
        return 1;
    BSAssertFail();
    return 0;
}

BOOL CGObjEventZone::EnterWorld(DWORD dwWorldRegion, GOBJ_PLACE place, GOBJ_PLACE place2,
                                float f, DWORD dwFlag)
{
    if (CGObjStruct::EnterWorld(dwWorldRegion, place, place2, f, dwFlag))
        return 1;
    BSAssertFail();
    return 0;
}

int CGObjEventZone::GetEventZoneID()
{
    if (m_pZoneRef)
        return *m_pZoneRef;
    return 0;
}

void CGObjEventZone::WriteToStream(CByteStream* pStream, int nMode)
{
    CGObjStruct::WriteToStream(pStream, nMode);
    BYTE byState = (BYTE)m_nState;
    pStream->Write<DWORD>(*m_pZoneRef);
    pStream->Write<BYTE>(byState);
}

// The original returns what slot 298 or the assert leaves in eax.
void CGObjEventZone::SetZoneState(int nState)
{
    m_nState = nState;
    if (nState == 1)
        CGObjStruct::vf298(0);
    else if (nState == 2)
        CGObjStruct::vf298(1);
    else
        BSAssertFail();
}

int CGObjEventZone::GetZoneState()
{
    return m_nState;
}
