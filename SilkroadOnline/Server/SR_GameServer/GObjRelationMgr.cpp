#include "SR_GameServer/GObjRelationMgr.h"

#include <math.h>

#include "ServerFramework/ServerDataExtern.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GameServerExtern.h"

CChunkAllocatorST<CGObjRelation> CGObjRelation::s_Pool(NULL, 0, 500, "CGObjRelation");

// CGObjRelation::vf01 (0x432d50)
void CGObjRelation::Detach(DWORD dwArg)
{
    if (m_pPublisher && m_pPublisher->m_pOwner)
        GObjChar_OnObserverLeft(m_pPublisher->m_pOwner, m_pOwner, dwArg);
    CObserver::Detach(dwArg);
}

// CGObjRelation::vf02 (0x432d20)
void CGObjRelation::OnNotify(CGObjChar* pSource, DWORD dwFlags)
{
    DWORD dwBits = dwFlags & m_dwMask;
    if (dwBits && m_pOwner)
        GObjChar_OnRelationNotify(m_pOwner, pSource, dwBits);
}

// CGObjRelation::vf03 (0x432c70)
void CGObjRelation::Release()
{
    if (m_bInUse)
    {
        m_bInUse = false;
        s_Pool.Free(this);
    }
    else
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
                  "CGObjRelation");
        BSAssertFail();
    }
}

// sub_432C40
CGObjRelation* CGObjRelation::Create()
{
    CGObjRelation* pRelation = s_Pool.Alloc();
    pRelation->m_bInUse = true;
    return pRelation;
}

// sub_432C50
void CGObjRelation::Destroy(CGObjRelation** ppRelation)
{
    CGObjRelation* pRelation = *ppRelation;
    if (!pRelation)
        return;
    if (pRelation->m_bInUse)
    {
        pRelation->m_bInUse = false;
        s_Pool.Free(pRelation);
    }
    *ppRelation = NULL;
}

// ---------------------------------------------------------------------------------------------

// sub_432D90
CGObjRelationMgr::CGObjRelationMgr()
{
    m_pOwner = NULL;
}

// sub_432E80
CGObjRelationMgr::~CGObjRelationMgr()
{
    Release();
}

// sub_432F00
BOOL CGObjRelationMgr::Init(CGObjChar* pOwner)
{
    if (!pOwner)
        BSAssertFail();
    m_pOwner = pOwner;
    if (GObjChar_IsPC(pOwner) == 1)
    {
        m_vecRelation.resize(7);                // sub_4335B0
        for (int i = 0; i < 7; ++i)
            m_vecRelation[i].SetOwner(pOwner);
    }
    m_Publisher.m_pOwner = pOwner;
    return TRUE;
}

// sub_432F90
void CGObjRelationMgr::Release()
{
    for (size_t i = 0; i < m_vecRelation.size(); ++i)
        m_vecRelation[i].Detach(0);
    m_Publisher.DetachAll(0);
    m_pOwner = NULL;
    m_vecRelation.clear();
    for (ObjObserverSet::iterator it = m_set2C.begin(); it != m_set2C.end(); ++it)
        (*it)->Detach(0);
    m_set2C.clear();
}

// sub_433100
void CGObjRelationMgr::Reset()
{
    for (size_t i = 0; i < m_vecRelation.size(); ++i)
        m_vecRelation[i].Detach(0);
    m_Publisher.DetachAll(0);
    m_vecRelation.clear();
    for (ObjObserverSet::iterator it = m_set2C.begin(); it != m_set2C.end(); ++it)
        (*it)->Detach(0);
    m_set2C.clear();
}

// The X / Z offset between two characters (sub_430AD0 with the regions of sub_485C10).
static void ObjRelation_GetOffset(float* pOut, CGObjChar* pFrom, CGObjChar* pTo)
{
    float afTo[3];
    float afFrom[3];
    const float* pToPos = GObjChar_GetPlacePos(pTo);
    const float* pFromPos = GObjChar_GetPlacePos(pFrom);
    afTo[0] = pToPos[0];
    afTo[1] = pToPos[1];
    afTo[2] = pToPos[2];
    afFrom[0] = pFromPos[0];
    afFrom[1] = pFromPos[1];
    afFrom[2] = pFromPos[2];
    WORD awRegion[2];
    const WORD* pToRegion = GObjChar_GetRegionID(pTo, &awRegion[0]);
    const WORD* pFromRegion = GObjChar_GetRegionID(pFrom, &awRegion[1]);
    Region_GetOffsetXZ(pOut, afFrom, afTo, pFromRegion, pToRegion);
}

// sub_433270
void CGObjRelationMgr::Notify(DWORD dwFlags)
{
    CPublisher::ObserverSet& observers = m_Publisher.m_setObservers;
    CPublisher::ObserverSet::iterator it = observers.begin();
    while (it != observers.end())
    {
        CGObjRelation* pRelation = static_cast<CGObjRelation*>(*it);
        ++it;
        if ((dwFlags & 1) && pRelation->m_nRange != -1)
        {
            BOOL bLeave = TRUE;
            CGObjChar* pObserver = pRelation->m_pOwner;
            if (pObserver)
            {
                float afOffset[3];
                ObjRelation_GetOffset(afOffset, m_pOwner, pObserver);
                float fSquare = afOffset[1] * afOffset[1] + afOffset[0] * afOffset[0]
                              + afOffset[2] * afOffset[2];
                double dDistance = sqrt(fSquare);
                if (!((double)(DWORD)pRelation->m_nRange < dDistance))
                    bLeave = FALSE;
            }
            if (bLeave)
            {
                pRelation->Detach(1);
                // BUG(GS-140): lower_bound instead of find: asserts while any observer with a
                // higher address is still registered.
                if (observers.lower_bound(pRelation) != observers.end())
                    BSAssertFail();
                continue;
            }
        }
        pRelation->OnNotify(m_pOwner, dwFlags);
    }

    if (!(dwFlags & 1) || m_vecRelation.empty())
        return;
    CGObjRelation* pRelation = GetRelation(0);
    if (!pRelation)
        return;
    int nRange = pRelation->m_nRange;
    if (nRange == -1 || !pRelation->m_pPublisher)
        return;
    CGObjChar* pTarget = pRelation->m_pPublisher->m_pOwner;
    if (pTarget)
    {
        float afOffset[3];
        ObjRelation_GetOffset(afOffset, m_pOwner, pTarget);
        float fLength = Vec3_Length(afOffset);
        if (!((double)(DWORD)nRange < fLength))
            return;
    }
    DetachFirst(1);
}

// sub_432B50
void CGObjRelationMgr::DetachFirst(DWORD dwArg)
{
    if (m_vecRelation.empty())
        BSAssertFail();
    if (m_vecRelation.empty())
    {
        BSAssertFail();
        return;
    }
    m_vecRelation[0].Detach(dwArg);
}

// sub_432BD0
CGObjRelation* CGObjRelationMgr::GetRelation(int nIndex)
{
    if (m_vecRelation.empty())
        BSAssertFail();
    if (nIndex >= 0 && (size_t)nIndex < m_vecRelation.size())
        return &m_vecRelation[nIndex];
    BSAssertFail();
    return NULL;
}

// sub_4F9A90
void CGObjRelation::Observe(CGObjChar* pTarget, DWORD dwMask, int nRange)
{
    m_dwMask = dwMask;
    m_nRange = nRange;
    if (m_pOwner && m_pOwner != pTarget->m_RelationMgr.m_pOwner)
    {
        Detach(0);
        pTarget->m_RelationMgr.m_Publisher.AddObserver(this);
    }
}
