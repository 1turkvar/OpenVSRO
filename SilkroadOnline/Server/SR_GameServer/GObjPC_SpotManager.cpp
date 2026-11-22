#include "SR_GameServer/GObjPC_SpotManager.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/PoolObject.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_Calls.h"
#include "SR_GameServer/GObjPC_Stream.h"
#include "SR_GameServer/GObjPCProvidedA.h"

namespace
{

// The position of a spot as the client gets it: three ints in one 12-byte write (sub_57A8F0,
// stream in esi: one bounds check for the twelve bytes).
struct SPOT_POSITION
{
    int     x;
    int     y;
    int     z;
};

C_ASSERT(sizeof(SPOT_POSITION) == 12);

inline SPOT_POSITION Spot_GetPosition(const sSpot* pSpot)
{
    SPOT_POSITION pos;
    pos.x = (int)pSpot->m_Place.x;
    pos.y = (int)pSpot->m_Place.y;
    pos.z = (int)pSpot->m_Place.z;
    return pos;
}

inline DWORD Spot_GetID(const sSpot* pSpot)
{
    return (DWORD)(DWORD_PTR)pSpot;
}

// The 0x30D7 notice of a removed spot, when the owner gets a message.
void SpotMgr_SendRemoved(CGObjPC_SpotManager* pMgr, sSpot* pSpot)
{
    CMsg* pMsg = pMgr->m_pOwner->AllocMsgForPeer(0x30D7);
    if (pMsg)
    {
        DWORD dwID = Spot_GetID(pSpot);
        pMsg->WriteBytes(&dwID, 4);
        pMgr->m_pOwner->SendMsgToPeer(pMsg);
    }
}

}   // namespace

// ---------------------------------------------------------------------------------------------
// sSpot

void sSpot::Release()
{
    PoolObject_Release(this, "sSpot");
}

sSpot* Spot_New()
{
    return PoolObject_Alloc<sSpot>();
}

void Spot_Delete(sSpot** pp)
{
    PoolObject_FreePtr(*pp);
}

void Spot_WriteToMsg(const sSpot* pSpot, CMsg* pMsg)
{
    SPOT_POSITION pos = Spot_GetPosition(pSpot);
    DWORD dwID = Spot_GetID(pSpot);
    pMsg->WriteBytes(&dwID, 4);
    pMsg->WriteBytes(&pSpot->m_byKind, 1);
    pMsg->WriteBytes(&pSpot->m_by28, 1);
    pMsg->WriteBytes(&pSpot->m_Place.wRegionID, 2);
    pMsg->WriteBytes(&pos, 12);
    if (pSpot->m_byKind & 2)
        pMsg->WriteBytes(&pSpot->m_dwObjID, 4);
}

CByteStream* Spot_WriteToStream(const sSpot* pSpot, CByteStream* pStream)
{
    SPOT_POSITION pos = Spot_GetPosition(pSpot);
    pStream->Write<DWORD>(Spot_GetID(pSpot))
        .Write<BYTE>(pSpot->m_byKind)
        .Write<BYTE>(pSpot->m_by28)
        .Write<WORD>(pSpot->m_Place.wRegionID)
        .Write<SPOT_POSITION>(pos);
    if (pSpot->m_byKind & 2)
        return &pStream->Write<DWORD>(pSpot->m_dwObjID);
    return pStream;
}

// ---------------------------------------------------------------------------------------------
// CGObjPC_SpotManager

CGObjPC_SpotManager::CGObjPC_SpotManager()
{
}

CGObjPC_SpotManager::~CGObjPC_SpotManager()
{
}

// sub_5797E0 (quest ID in eax; manager, kind, +28, the object ID, the flag and the place
// pushed): with the flag the spots of the quest go first; the new spot is announced (0x30D6).
// Returns the spot.
int SpotMgr_RegisterSpot(DWORD dwArg1, CGObjPC_SpotManager* pMgr, BYTE byKind, DWORD dwArg3,
                         DWORD dwObjID, DWORD dwArg5, GOBJ_PLACE place)
{
    if (dwArg5)
        SpotMgr_UnregisterSpotByQuest(pMgr, dwArg1);
    sSpot* pSpot = Spot_New();
    pSpot->m_byKind = byKind;
    pSpot->m_Place = place;
    pSpot->m_dwObjID = dwObjID;
    pSpot->m_dwQuestID = dwArg1;
    pSpot->m_by28 = (BYTE)dwArg3;
    pMgr->m_listSpot.push_back(pSpot);

    CMsg* pMsg = pMgr->m_pOwner->AllocMsgForPeer(0x30D6);
    if (pMsg)
    {
        Spot_WriteToMsg(pSpot, pMsg);
        pMgr->m_pOwner->SendMsgToPeer(pMsg);
    }
    return (int)(INT_PTR)pSpot;
}

// sub_5798B0 (ID in ecx, manager pushed): the spot of the ID removed (0x30D7). eax: the list's
// head node when there is no such spot, else the address of the erase's iterator temporary (a
// stack address; the address of a local here).
BOOL SpotMgr_UnregisterSpot(DWORD dwSpotID, CGObjPC_SpotManager* pMgr)
{
    CGObjPC_SpotManager::SpotList& list = pMgr->m_listSpot;
    for (CGObjPC_SpotManager::SpotList::iterator it = list.begin(); it != list.end(); ++it)
    {
        sSpot* pSpot = *it;
        if (Spot_GetID(pSpot) != dwSpotID)
            continue;
        SpotMgr_SendRemoved(pMgr, pSpot);
        Spot_Delete(&pSpot);
        CGObjPC_SpotManager::SpotList::iterator itNext = list.erase(it);
        return (BOOL)(INT_PTR)&itNext;
    }
    return (BOOL)(INT_PTR)list.end()._Mynode();
}

// sub_579950 (__stdcall manager, quest ID): every spot of the quest removed (0x30D7 each).
// Returns the address of the list (+04).
BOOL SpotMgr_UnregisterSpotByQuest(CGObjPC_SpotManager* pMgr, DWORD dwQuestID)
{
    CGObjPC_SpotManager::SpotList& list = pMgr->m_listSpot;
    CGObjPC_SpotManager::SpotList::iterator it = list.begin();
    while (it != list.end())
    {
        sSpot* pSpot = *it;
        if (pSpot->m_dwQuestID != dwQuestID)
        {
            ++it;
            continue;
        }
        SpotMgr_SendRemoved(pMgr, pSpot);
        Spot_Delete(&pSpot);
        it = list.erase(it);
    }
    return (BOOL)(INT_PTR)&list;
}

// sub_579A60 (stream in eax, manager in ecx; CGObjPC::vf294): the count (a BYTE) and every
// spot. Returns the stream.
CByteStream* SpotManager_WriteToStream(CByteStream* pStream, CGObjPC_SpotManager* pMgr)
{
    CByteStream* pResult = &pStream->Write<BYTE>((BYTE)pMgr->m_listSpot.size());
    for (CGObjPC_SpotManager::SpotList::iterator it = pMgr->m_listSpot.begin();
         it != pMgr->m_listSpot.end(); ++it)
    {
        pResult = Spot_WriteToStream(*it, pStream);
    }
    return pResult;
}

// sub_579AC0 (__stdcall; CGObjPC::vf214): every spot given back (no notice), the list emptied,
// the owner NULL. Returns the list's head node.
int SpotManager_Clear(CGObjPC_SpotManager* pMgr)
{
    for (CGObjPC_SpotManager::SpotList::iterator it = pMgr->m_listSpot.begin();
         it != pMgr->m_listSpot.end(); ++it)
    {
        sSpot* pSpot = *it;
        Spot_Delete(&pSpot);
    }
    pMgr->m_listSpot.clear();
    pMgr->m_pOwner = NULL;
    return (int)(INT_PTR)pMgr->m_listSpot.end()._Mynode();
}

// ---------------------------------------------------------------------------------------------
// The pool (initializer 0x579BA0, atexit 0x579C60).

CChunkAllocatorST<sSpot> sSpot::s_Pool(NULL, 0, 500, "sSpot");
