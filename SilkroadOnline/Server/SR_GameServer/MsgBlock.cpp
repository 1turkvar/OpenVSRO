#include "SR_GameServer/MsgBlockTerrain.h"

#include <algorithm>
#include <new>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"         // g_pBSNet
#include "SR_GameServer/AgentMsg.h"
#include "SR_GameServer/FleaMarket.h"              // GObjPC_GetClientContext
#include "EngineCommon/EngineMath.h"                // Vec3_Normalize
#include "SR_GameServer/GameNet.h"                 // GameMsg_Alloc, GObjPC_SendBufferSplit
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjChar.h"                // m_pCmdSource
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_Basic.h"            // GObjPC_IsStateByte11Set
#include "SR_GameServer/GObjPCProvidedB.h"         // g_PCDataBuffer
#include "SR_GameServer/MapFind.h"
#include "SR_GameServer/MsgStream.h"
#include "SR_GameServer/Region.h"
#include "SR_GameServer/RgnObject.h"

std::vector<int> g_avecTerrainBlockDirs[9];

namespace
{

// The stream 0xCD7DFC (0x18 bytes, a CMsgStream; +14 the source 0xCD7E10). The blocks attach it
// to a packet or to the data buffer 0xC66A00 for each use.
DWORD s_adwBlockStream[sizeof(CMsgStream) / sizeof(DWORD)];
C_ASSERT(sizeof(s_adwBlockStream) == 0x18);

inline CMsgStream& BlockStream()
{
    return *reinterpret_cast<CMsgStream*>(s_adwBlockStream);
}

// sub_42C8F0 on the stream 0xCD7DFC.
inline CMsgStream& BlockStream_Attach(CMsg* pMsg)
{
    CMsgStream& stream = BlockStream();
    new (&stream) CMsgStream(pMsg);
    return stream;
}

// The data buffer 0xC66A00 emptied and the stream 0xCD7DFC attached to it (inlined
// sub_4CBDE0).
inline CMsgStream& BlockStream_AttachBuffer()
{
    g_PCDataBuffer.nSize = 0;
    g_PCDataBuffer.dw08 = 0;
    CMsgStream& stream = BlockStream();
    stream.AttachBuffer(&g_PCDataBuffer);
    return stream;
}

// The agent message 0xCD7E18 of the layer sends.
CAgentMsg s_BlockAgentMsg;

inline WORD GetLayerID(CGObj* pObj)
{
    return pObj->m_WorldContext.m_wLayerID;
}

// sub_537800: the direction lists of g_avecTerrainBlockDirs, once.
const int s_anTerrainDirs[] =
{
    0, 1, 2, 3, 5,
    0, 1, 2,
    0, 1, 2, 4, 7,
    0, 3, 5,
    2, 4, 7,
    0, 3, 5, 6, 7,
    5, 6, 7,
    2, 4, 5, 6, 7,
    0, 1, 2, 3, 4, 5, 6, 7,
};
const int s_anTerrainDirCount[9] = { 5, 3, 5, 3, 3, 5, 3, 5, 8 };

void InitTerrainBlockDirs()
{
    if (!g_avecTerrainBlockDirs[0].empty())
        return;
    const int* pDir = s_anTerrainDirs;
    for (int nList = 0; nList < 9; ++nList)
    {
        for (int i = 0; i < s_anTerrainDirCount[nList]; ++i)
            g_avecTerrainBlockDirs[nList].push_back(*pDir++);
    }
}

} // namespace

// ---------------------------------------------------------------------------------------------
// CMsgBlock

CMsgBlock::CMsgBlock()
{
    m_dwID = 0;
    m_pRegion = NULL;
}

BOOL CMsgBlock::Initialize(CRegion* pRegion, DWORD dwID, WORD wLayerCount)
{
    if (!pRegion)
        BSAssertFail();
    m_pRegion = pRegion;
    m_dwID = dwID;
    m_Layers.m_vecLayer.resize(wLayerCount);
    return TRUE;
}

BOOL CMsgBlock::AddObject(CGObj* pObj, CMsgBlock* pFrom, BYTE byReason)
{
    WORLD_LAYER_OBJS* pLayer = m_Layers.GetLayer(GetLayerID(pObj));
    MsgBlockDiffMap::iterator it = m_mapDiff.end();
    if (pFrom)
        it = m_mapDiff.find(pFrom);
    if (!pFrom || it == m_mapDiff.end())
    {
        for (UINT i = 0; i < m_vecLinked.size(); ++i)
        {
            CMsgBlock* pBlock = m_vecLinked[i];
            pBlock->SendObjectsTo(pObj, 1);
            pBlock->NotifyEnter(pObj, byReason);
        }
        SendObjectsTo(pObj, 1);
        NotifyEnter(pObj, byReason);
    }
    else
    {
        MsgBlockVector& vecNew = it->second;
        for (UINT i = 0; i < vecNew.size(); ++i)
        {
            CMsgBlock* pBlock = vecNew[i];
            pBlock->SendObjectsTo(pObj, 1);
            pBlock->NotifyEnter(pObj, byReason);
        }
    }
    if (pObj->IsPC() == 1)
        ++pLayer->wPCCount;
    return InsertObject(pObj);
}

int CMsgBlock::RemoveObject(CGObj* pObj, CMsgBlock* pTo)
{
    WORLD_LAYER_OBJS* pLayer = m_Layers.GetLayer(GetLayerID(pObj));
    CGObj* pFound;
    if (pObj->IsPC() == 1)
    {
        pFound = MapDetachValue(pLayer->mapPC, pObj->m_dwGameID);
        --pLayer->wPCCount;
    }
    else
    {
        pFound = MapDetachValue(pLayer->mapObj, pObj->m_dwGameID);
    }
    if (pFound != pObj)
        BSAssertFail();

    if (pTo)
    {
        MsgBlockDiffMap::iterator it = m_mapDiff.find(pTo);
        if (it != m_mapDiff.end())
        {
            MsgBlockVector& vecGone = it->second;
            for (UINT i = 0; i < vecGone.size(); ++i)
            {
                CMsgBlock* pBlock = vecGone[i];
                pBlock->SendObjectsTo(pObj, 2);
                pBlock->NotifyLeave(pObj);
            }
            return (int)vecGone.size();
        }
    }
    for (UINT i = 0; i < m_vecLinked.size(); ++i)
    {
        CMsgBlock* pBlock = m_vecLinked[i];
        pBlock->SendObjectsTo(pObj, 2);
        pBlock->NotifyLeave(pObj);
    }
    SendObjectsTo(pObj, 2);
    return NotifyLeave(pObj);
}

int CMsgBlock::Link(CMsgBlock* pBlock)
{
    if (!pBlock || pBlock == this)
    {
        BSAssertFail();
        return 0;
    }
    if (std::find(m_vecLinked.begin(), m_vecLinked.end(), pBlock) != m_vecLinked.end())
    {
        if (m_mapDiff.find(pBlock) == m_mapDiff.end())
            BSAssertFail();
        return 1;
    }
    m_vecLinked.push_back(pBlock);
    if (m_mapDiff.find(pBlock) != m_mapDiff.end())
        BSAssertFail();
    MsgBlockVector vecEmpty;
    m_mapDiff.insert(MsgBlockDiffMap::value_type(pBlock, vecEmpty));
    return 1;
}

WORD CMsgBlock::SendToLayer(WORD wLayerID, CMsg* pMsg)
{
    SendToLayerPCs(wLayerID, pMsg);
    for (MsgBlockVector::iterator it = m_vecLinked.begin(); it != m_vecLinked.end(); ++it)
    {
        if (*it && (*it)->IsRegionEnabled() == 1)
            (*it)->SendToLayerPCs(wLayerID, pMsg);
    }
    pMsg->SkipRemaining();
    return pMsg->m_wReadPos;
}

void CMsgBlock::BuildDiffs()
{
    for (MsgBlockDiffMap::iterator it = m_mapDiff.begin(); it != m_mapDiff.end(); ++it)
        CollectDiff(it->first, &it->second);
}

void CMsgBlock::GetObjLayerPCs(CGObj* pObj, LayerPCMap::iterator* pItFirst, DWORD* pdwCount)
{
    m_Layers.GetPCs(GetLayerID(pObj), pItFirst, pdwCount);
}

void CMsgBlock::GetObjLayerObjs(CGObj* pObj, LayerObjMap::iterator* pItFirst,
                                DWORD* pdwCount)
{
    m_Layers.GetObjs(GetLayerID(pObj), pItFirst, pdwCount);
}

WORD CMsgBlock::GetObjLayerPCCount(CGObj* pObj)
{
    return m_Layers.GetLayer(GetLayerID(pObj))->wPCCount;
}

WORD CMsgBlock::GetLayerPCCount(const WORD* pwWorldLayer)
{
    return m_Layers.GetLayer(pwWorldLayer[1])->wPCCount;
}

DWORD CMsgBlock::IsRegionEnabled()
{
    if (!m_pRegion)
        return 0;
    return m_pRegion->m_dw0C;
}

int CMsgBlock::GetExtraLinkCount()
{
    return (int)m_vecLinked.size() - 8;
}

void CMsgBlock::SendToLayerPCs(WORD wLayerID, CMsg* pMsg)
{
    if (wLayerID == 0xFFFF)
    {
        for (UINT i = 1; ; ++i)
        {
            if (m_Layers.m_vecLayer.empty())
                BSAssertFail();
            if (i >= m_Layers.m_vecLayer.size() + 1)
                break;
            WORLD_LAYER_OBJS* pLayer = m_Layers.GetLayer((WORD)i);
            // BUG(GS-930): the first layer without players ends the loop; the players of the
            // layers after it do not get the message.
            if (pLayer->mapPC.empty())
                break;
            s_BlockAgentMsg.Reset();
            SendToPCs(pLayer, pMsg);
        }
        return;
    }
    WORLD_LAYER_OBJS* pLayer = m_Layers.GetLayer(wLayerID);
    if (!pLayer->mapPC.empty())
    {
        s_BlockAgentMsg.Reset();
        SendToPCs(pLayer, pMsg);
    }
}

int CMsgBlock::SendObjectsTo(CGObj* pObj, BYTE byMode)
{
    if (!pObj)
        return BSAssertFail();
    int nResult = pObj->IsPC();
    if (!nResult)
        return nResult;
    CGObjPC* pPC = static_cast<CGObjPC*>(pObj);
    if (byMode == 2)
    {
        nResult = GObjPC_IsStateByte11Set(pPC);
        if (!nResult || !static_cast<CGObjChar*>(pObj)->m_pCmdSource)
            return nResult;
        nResult = WriteGameIDs(pObj);
    }
    else
    {
        if (byMode != 1)
            return BSAssertFail();
        nResult = WriteSpawnData(pObj);
    }
    WORD wCount = (WORD)nResult;
    if (!nResult)
        return nResult;

    CMsg* pMsg = pObj->AllocMsgForPeer(0x3017);
    if (!pMsg)
        return 0;
    pMsg->WriteBytes(&byMode, 1);
    pMsg->WriteBytes(&wCount, 2);
    pObj->SendMsgToPeer(pMsg);
    GObjPC_SendBufferSplit(&g_PCDataBuffer, pPC, 0x3019);
    pMsg = pObj->AllocMsgForPeer(0x3018);
    if (!pMsg)
        return 0;
    return pObj->SendMsgToPeer(pMsg);
}

LONG CMsgBlock::NotifyEnter(CGObj* pObj, BYTE byReason)
{
    WORLD_LAYER_OBJS* pLayer = m_Layers.GetLayer(GetLayerID(pObj));
    BOOL bPC = pObj->IsPC();
    if (bPC == 1)
        ++pLayer->wPCCount;
    if (pLayer->mapPC.empty())
        return bPC;

    CMsg* pMsg = GameMsg_Alloc(0x3015);
    CMsgStream& stream = BlockStream_Attach(pMsg);
    pObj->WriteToStream(&stream, 2);
    stream.Write<BYTE>(byReason);
    if (byReason == 5 || byReason == 6)
    {
        if (pObj->IsItem() != 1)
            BSAssertFail();
        stream.Write<DWORD>(*(const DWORD*)((const BYTE*)pObj + 0x154));
    }
    stream.Detach(pMsg);
    SendToLayerPCs(GetLayerID(pObj), pMsg);
    pMsg->SkipRemaining();
    return g_pBSNet->ReleaseMsg(pMsg);
}

LONG CMsgBlock::NotifyLeave(CGObj* pObj)
{
    WORLD_LAYER_OBJS* pLayer = m_Layers.GetLayer(GetLayerID(pObj));
    BOOL bPC = pObj->IsPC();
    if (bPC == 1)
        --pLayer->wPCCount;
    if (pLayer->mapPC.empty())
        return bPC;

    CMsg* pMsg = GameMsg_Alloc(0x3016);
    DWORD dwGameID = pObj->m_dwGameID;
    pMsg->WriteBytes(&dwGameID, 4);
    SendToLayerPCs(GetLayerID(pObj), pMsg);
    pMsg->SkipRemaining();
    return g_pBSNet->ReleaseMsg(pMsg);
}

BOOL CMsgBlock::InsertObject(CGObj* pObj)
{
    WORLD_LAYER_OBJS* pLayer = m_Layers.GetLayer(GetLayerID(pObj));
    BOOL bPC = pObj->IsPC();
    DWORD dwGameID = pObj->m_dwGameID;
    if (bPC == 1)
    {
        if (MapFindValue(pLayer->mapPC, dwGameID))
            BSAssertFail();
        return MapInsertIfAbsent(pLayer->mapPC, pObj->m_dwGameID, static_cast<CGObjPC*>(pObj));
    }
    if (MapFindValue(pLayer->mapObj, dwGameID))
        BSAssertFail();
    return MapInsertIfAbsent(pLayer->mapObj, pObj->m_dwGameID, pObj);
}

int CMsgBlock::WriteSpawnData(CGObj* pObj)
{
    WORD wLayerID = GetLayerID(pObj);
    LayerPCMap::iterator itPC;
    DWORD dwPCs = 0;
    LayerObjMap::iterator itObj;
    DWORD dwObjs = 0;
    m_Layers.GetPCs(wLayerID, &itPC, &dwPCs);
    m_Layers.GetObjs(wLayerID, &itObj, &dwObjs);
    LayerObjMap& mapObj0 = m_Layers.m_Layer0.mapObj;
    DWORD dwObjs0 = (DWORD)mapObj0.size();
    LayerObjMap::iterator itObj0 = mapObj0.begin();
    if (!dwPCs && !dwObjs && !dwObjs0)
        return 0;

    CMsgStream& stream = BlockStream_AttachBuffer();
    DWORD i;
    for (i = 0; i < dwPCs; ++i, ++itPC)
        static_cast<CGObj*>(itPC->second)->WriteToStream(&stream, 2);
    // For a player in layer 0 the objects of layer 0 come twice (its layer and layer 0).
    BOOL bPC = pObj->IsPC();
    for (i = 0; i < dwObjs; ++i, ++itObj)
    {
        CGObj* pOther = itObj->second;
        pOther->WriteToStream(&stream, 2);
        if (bPC == 1 && pOther->IsNPCNPC())
            pOther->RaiseEvent2(10, 0, pObj);
    }
    for (i = 0; i < dwObjs0; ++i, ++itObj0)
    {
        CGObj* pOther = itObj0->second;
        pOther->WriteToStream(&stream, 2);
        if (bPC == 1 && pOther->IsNPCNPC())
            pOther->RaiseEvent2(10, 0, pObj);
    }
    stream.DetachBuffer(&g_PCDataBuffer);
    return (int)(dwPCs + dwObjs + dwObjs0);
}

int CMsgBlock::WriteGameIDs(CGObj* pObj)
{
    WORD wLayerID = GetLayerID(pObj);
    LayerPCMap::iterator itPC;
    DWORD dwPCs = 0;
    LayerObjMap::iterator itObj;
    DWORD dwObjs = 0;
    m_Layers.GetPCs(wLayerID, &itPC, &dwPCs);
    m_Layers.GetObjs(wLayerID, &itObj, &dwObjs);
    LayerObjMap& mapObj0 = m_Layers.m_Layer0.mapObj;
    DWORD dwObjs0 = (DWORD)mapObj0.size();
    LayerObjMap::iterator itObj0 = mapObj0.begin();
    if (!dwPCs && !dwObjs && !dwObjs0)
        return 0;

    CMsgStream& stream = BlockStream_AttachBuffer();
    DWORD i;
    for (i = 0; i < dwPCs; ++i, ++itPC)
        stream.Write<DWORD>(static_cast<CGObj*>(itPC->second)->m_dwGameID);
    for (i = 0; i < dwObjs; ++i, ++itObj)
        stream.Write<DWORD>(itObj->second->m_dwGameID);
    for (i = 0; i < dwObjs0; ++i, ++itObj0)
        stream.Write<DWORD>(itObj0->second->m_dwGameID);
    stream.DetachBuffer(&g_PCDataBuffer);
    return (int)(dwPCs + dwObjs + dwObjs0);
}

void CMsgBlock::CollectDiff(CMsgBlock* pKey, MsgBlockVector* pOut)
{
    if (!pOut->empty())
        BSAssertFail();
    for (MsgBlockVector::iterator it = m_vecLinked.begin(); it != m_vecLinked.end(); ++it)
    {
        CMsgBlock* pBlock = *it;
        if (pBlock && pBlock != pKey &&
            std::find(pKey->m_vecLinked.begin(), pKey->m_vecLinked.end(), pBlock) ==
                pKey->m_vecLinked.end())
        {
            pOut->push_back(pBlock);
        }
    }
}

void CMsgBlock::SendToPCs(WORLD_LAYER_OBJS* pLayer, CMsg* pMsg)
{
    LayerPCMap::iterator it = pLayer->mapPC.begin();
    DWORD dwCount = (DWORD)pLayer->mapPC.size();
    if (!dwCount)
        return;
    for (DWORD i = 0; i < dwCount; ++i, ++it)
    {
        CGObjPC* pPC = it->second;
        if (static_cast<CGObj*>(pPC)->IsPC() != 1)
            BSAssertFail();
        s_BlockAgentMsg.AddTargetClient(GObjPC_GetClientContext(pPC));
    }
    s_BlockAgentMsg.Send(pMsg);
}

// ---------------------------------------------------------------------------------------------
// CMsgBlockObject

BOOL CMsgBlockObject::Initialize(CRegion* pRegion, DWORD dwID, WORD wLayerCount)
{
    return CMsgBlock::Initialize(pRegion, dwID, wLayerCount) != 0;
}

BOOL CMsgBlockObject::Contains(GOBJ_PLACE place)
{
    return (short)place.wRegionID < 0 &&
           (DWORD)NavCell_GetCellIndex((void*)place.dw00, &place) == m_dwID;
}

DWORD CMsgBlockObject::CollectObjectRegionBlocks(MsgBlockVector* pOut)
{
    // The 12-byte result of slot 7 is not used. The return value is what the original leaves
    // in eax: the result of slot 7 without linked blocks, else their count.
    BYTE abResult[12];
    void* pNav = static_cast<CRgnObject*>(m_pRegion)->m_pNav;
    DWORD dwResult = (DWORD)(DWORD_PTR)NavRegion_Slot7(pNav, abResult, m_dwID);
    for (UINT i = 0; i < m_vecLinked.size(); ++i)
    {
        dwResult = (DWORD)m_vecLinked.size();
        CMsgBlock* pBlock = m_vecLinked[i];
        CRegion* pRegion = pBlock->m_pRegion;
        if (pRegion->m_nType == -1)
            BSAssertFail();
        if ((DWORD)pRegion->m_nType >= 2)
            pOut->push_back(pBlock);
    }
    return dwResult;
}

// ---------------------------------------------------------------------------------------------
// CMsgBlockTerrain

void TERRAIN_QUAD::SetCorners(const float* pafCorner)
{
    float* pDst = &afCorner[0][0];
    for (int i = 0; i < 12; ++i)
        pDst[i] = pafCorner[i];
    Plane_FromPoints(afPlane, afCorner[0], afCorner[1], afCorner[2]);
}

void Plane_FromPoints(float* pafPlane, const float* p1, const float* p2, const float* p3)
{
    float e1x = p3[0] - p1[0];
    float e1y = p3[1] - p1[1];
    float e1z = p3[2] - p1[2];
    float e2x = p2[0] - p1[0];
    float e2y = p2[1] - p1[1];
    float e2z = p2[2] - p1[2];
    float n[3];
    n[0] = e1z * e2y - e2z * e1y;
    n[1] = e2z * e1x - e1z * e2x;
    n[2] = e1y * e2x - e1x * e2y;
    Vec3_Normalize(n);
    pafPlane[0] = n[0];
    pafPlane[1] = n[1];
    pafPlane[2] = n[2];
    pafPlane[3] = -(n[2] * p1[2] + n[1] * p1[1] + n[0] * p1[0]);
}

CMsgBlockTerrain::CMsgBlockTerrain()
{
    m_Quad.afPlane[3] = 0.0f;
    m_Quad.afPlane[2] = 0.0f;
    m_Quad.afPlane[1] = 0.0f;
    m_Quad.afPlane[0] = 0.0f;
    InitTerrainBlockDirs();
}

BOOL CMsgBlockTerrain::Initialize(CRegion* pRegion, DWORD dwID, WORD wLayerCount)
{
    BOOL bResult = CMsgBlock::Initialize(pRegion, dwID, wLayerCount);
    if (!bResult)
        return bResult;
    float fX = (float)((double)HIWORD(dwID) * 320.0);
    float fZ = (float)((double)LOWORD(dwID) * 320.0);
    float fX0 = (float)(fX + 0.0);
    float fY = (float)(0.0 + 0.0);
    float fZ0 = (float)(fZ + 0.0);
    float fZ1 = (float)(fZ + 320.0);
    float fX1 = (float)(fX + 320.0);
    float afCorner[12] =
    {
        fX0, fY, fZ0,
        fX0, fY, fZ1,
        fX1, fY, fZ1,
        fX1, fY, fZ0,
    };
    m_Quad.SetCorners(afCorner);
    return TRUE;
}

BOOL CMsgBlockTerrain::Contains(GOBJ_PLACE place)
{
    return (int)(place.x / 320.0) == HIWORD(m_dwID) && (int)(place.z / 320.0) == LOWORD(m_dwID);
}

WORD CMsgBlockTerrain::SendToLayer(WORD wLayerID, CMsg* pMsg)
{
    return CMsgBlock::SendToLayer(wLayerID, pMsg);
}

BOOL CMsgBlockTerrain::LinkObjectBlock(CMsgBlock* pBlock)
{
    for (UINT i = 0; i < m_vecLinked.size(); ++i)
    {
        CMsgBlock* pLinked = m_vecLinked[i];
        pLinked->Link(pBlock);
        pBlock->Link(pLinked);
        CRegion* pRegion = pLinked->m_pRegion;
        if (pRegion->m_nType == -1)
            BSAssertFail();
        if ((DWORD)pRegion->m_nType < 2 || pLinked->GetExtraLinkCount() <= 0)
            continue;
        for (UINT k = 8; ; )
        {
            CMsgBlock* pExtra;
            if (pLinked->m_vecLinked.size() <= 8 || k >= pLinked->m_vecLinked.size())
            {
                BSAssertFail();
                pExtra = NULL;
                BSAssertFail();
            }
            else
            {
                pExtra = pLinked->m_vecLinked[k];
                if (!pExtra)
                    BSAssertFail();
            }
            // A NULL entry is used after the asserts like in the original.
            if (pExtra != pBlock)
            {
                pExtra->Link(pBlock);
                pBlock->Link(pExtra);
            }
            ++k;
            if ((int)(k - 8) >= pLinked->GetExtraLinkCount())
                break;
        }
    }
    pBlock->Link(this);
    Link(pBlock);
    return TRUE;
}
