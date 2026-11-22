#include "SR_GameServer/CmdSrcNet.h"

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "SR_GameServer/GameServerExtern.h"

extern IBSNet* g_pBSNet;

CCmdDispatcher* g_pCmdDispatcher = NULL;
COpcodeFilterMap g_mapOpcodeFilter;

// ---------------------------------------------------------------------------------------------
// CCmdSource

CCmdSource::~CCmdSource()
{
    m_pOwner = NULL;
    if (m_CmdQue.GetSize())
        BSAssertFail();
}

BOOL CCmdSource::PushCmd(CMsg* pMsg)
{
    if (m_CmdQue.m_nMaxSize != -1 && m_CmdQue.m_Que.size() >= (unsigned)m_CmdQue.m_nMaxSize)
        return FALSE;
    m_CmdQue.m_Que.push_back(pMsg);
    return TRUE;
}

void CCmdSource::ProcessCmds()
{
    CMsg* pMsg = NULL;
    while (m_CmdQue.Pop(pMsg) == TRUE)
    {
        if (m_pOwner)
            GObjChar_OnCmd(m_pOwner, pMsg);
        pMsg->m_wReadPos = pMsg->m_wWritePos;
        ReleaseCmdMsg(pMsg);
    }
}

// ---------------------------------------------------------------------------------------------
// CCmdSrcNet

CCmdSrcNet::CCmdSrcNet()
{
    m_Info.Clear();
    m_dwCreateTick = GetTickCount();
    m_Info.Clear();
}

CCmdSrcNet::~CCmdSrcNet()
{
    m_pOwner = NULL;
    CCmdSource::ProcessCmds();
    if (m_Info.dwJID)
        GetSingleton_CCmdDispatcher()->Remove(m_Info.dwJID);
    m_Info.Clear();
}

CMsg* CCmdSrcNet::AllocCmdMsg(WORD wOpcode)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(wOpcode);
    return pMsg;
}

LONG CCmdSrcNet::ReleaseCmdMsg(CMsg* pMsg)
{
    return g_pBSNet->ReleaseMsg(pMsg);
}

DWORD_PTR CCmdSrcNet::Destroy()
{
    // Without an object the original leaves the caller's eax (the caller never passes NULL).
    DWORD_PTR dwThis = (DWORD_PTR)this;
    if (this)
        delete this;
    return dwThis;
}

BOOL CCmdSrcNet::Register()
{
    return GetSingleton_CCmdDispatcher()->Add(m_Info.dwJID, this);
}

BOOL CCmdSrcNet::Unregister()
{
    return GetSingleton_CCmdDispatcher()->Remove(m_Info.dwJID) != NULL;
}

BOOL CCmdSrcNet::Init(CGObjChar* pOwner, const GAME_USER_INFO* pInfo)
{
    if (GObjChar_IsPC(pOwner) != 1)
        BSAssertFail();
    m_pOwner = pOwner;
    memcpy(&m_Info, pInfo, sizeof(m_Info));
    return TRUE;
}

void CCmdSrcNet::SetExtra(BYTE byKind, const DWORD* pValue)
{
    if (byKind > 4)
        BSAssertFail();
    GAME_USER_EXTRA& extra = m_Info.aExtra[byKind - 3];
    extra.adwValue[0] = pValue[0];
    extra.adwValue[1] = pValue[1];
    extra.adwValue[2] = pValue[2];
    extra.bSet = 1;
    extra.adwValue[3] = pValue[3];
}

void CCmdSrcNet::ClearExtra(BYTE byKind)
{
    if (byKind > 4)
        BSAssertFail();
    m_Info.aExtra[byKind - 3].bSet = 0;
}

BOOL CCmdSrcNet::GetExtra(BYTE byKind, DWORD* pValue)
{
    if (byKind > 4)
        BSAssertFail();
    const GAME_USER_EXTRA& extra = m_Info.aExtra[byKind - 3];
    if (!extra.bSet)
        return FALSE;
    pValue[0] = extra.adwValue[0];
    pValue[1] = extra.adwValue[1];
    pValue[2] = extra.adwValue[2];
    pValue[3] = extra.adwValue[3];
    return TRUE;
}

BOOL CCmdSrcNet::IsGMByLevel()
{
    return GetSingleton_CGMLevelManager()->HasGMLevelForIP(m_Info.bySecLevel);
}

BOOL CCmdSrcNet::HasGMPermission(WORD wCommand)
{
    return GetSingleton_CGMLevelManager()->HasCommandLevel(wCommand, m_Info.bySecLevel);
}

// ---------------------------------------------------------------------------------------------
// CCmdDispatcher

void CCmdDispatcher::Dispatch(CMsg* pMsg)
{
    DWORD dwJID = 0;
    if ((int)pMsg->m_wReadPos + 4 > (int)pMsg->m_wWritePos)
    {
        pMsg->m_wReadPos = pMsg->m_wWritePos;
        return;
    }
    pMsg->m_bReadForward = 0;
    pMsg->PopBack(dwJID);
    pMsg->m_bReadForward = 1;
    CCmdSrcNet* pSource = Find(dwJID);
    if (pSource)
    {
        BOOL bPushed = pSource->PushCmd(pMsg);
        if (bPushed == TRUE)
        {
            InterlockedIncrement(&pMsg->m_lRefCount);
            return;
        }
        if (bPushed)
            return;
    }
    pMsg->m_wReadPos = pMsg->m_wWritePos;
}

CCmdSrcNet* CCmdDispatcher::Find(DWORD dwJID)
{
    CmdSrcNetMap::iterator it = m_mapSource.find(dwJID);
    if (it == m_mapSource.end())
        return NULL;
    return it->second;
}

BOOL CCmdDispatcher::Add(DWORD dwJID, CCmdSrcNet* pSource)
{
    if (Find(dwJID))
        return FALSE;
    m_mapSource.insert(CmdSrcNetMap::value_type(dwJID, pSource));
    return TRUE;
}

CCmdSrcNet* CCmdDispatcher::Remove(DWORD dwJID)
{
    CCmdSrcNet* pSource = NULL;
    CmdSrcNetMap::iterator it = m_mapSource.find(dwJID);
    if (it != m_mapSource.end())
    {
        pSource = it->second;
        m_mapSource.erase(it);
    }
    return pSource;
}

// ---------------------------------------------------------------------------------------------
// The opcode filters

void COpcodeFilter::Add(WORD wOpcode)
{
    for (size_t i = 0; i < m_vecOpcode.size(); ++i)
    {
        if (m_vecOpcode[i] == wOpcode)
            return;
    }
    m_vecOpcode.push_back(wOpcode);
}

BOOL COpcodeFilter::IsNotListed(WORD wOpcode)
{
    for (size_t i = 0; i < m_vecOpcode.size(); ++i)
    {
        if (m_vecOpcode[i] == wOpcode)
            return FALSE;
    }
    return TRUE;
}

BOOL COpcodeFilter::IsListed(WORD wOpcode)
{
    for (size_t i = 0; i < m_vecOpcode.size(); ++i)
    {
        if (m_vecOpcode[i] == wOpcode)
            return TRUE;
    }
    return FALSE;
}

COpcodeFilterMap::~COpcodeFilterMap()
{
    for (iterator it = begin(); it != end(); ++it)
    {
        if (it->second)
            delete it->second;
    }
    clear();
}

BOOL OpcodeFilter_Register(BYTE byKind, COpcodeFilter* pFilter)
{
    if (g_mapOpcodeFilter.find(byKind) != g_mapOpcodeFilter.end())
        return FALSE;
    g_mapOpcodeFilter[byKind] = pFilter;
    return TRUE;
}

COpcodeFilter* OpcodeFilter_GetKind2()
{
    OpcodeFilterMap::iterator it = g_mapOpcodeFilter.find(2);
    if (it == g_mapOpcodeFilter.end())
        BSAssertFail();
    return it->second;
}

namespace
{

// 0x40b520: the dynamic initializer of the static object 0xCC3F88 (no data of its own).
struct COpcodeFilterInit
{
    COpcodeFilterInit()
    {
        OpcodeFilter_Register(0, new COpcodeFilter(&COpcodeFilter::IsListed));
        OpcodeFilter_Register(1, new COpcodeFilter(&COpcodeFilter::IsNotListed));
        OpcodeFilter_Register(2, new COpcodeFilter(&COpcodeFilter::IsListed));
        OpcodeFilter_Register(3, new COpcodeFilter(&COpcodeFilter::IsListed));
    }
};

COpcodeFilterInit s_OpcodeFilterInit;

}

// ---------------------------------------------------------------------------------------------
// CGMLevelManager (game server only)

// 0x82a070. The checked iterator of the original throws "invalid map/set<T> iterator" (sub_82A660)
// on a dereference of end(), which the end() test before it rules out.
BOOL CGMLevelManager::HasCommandLevel(WORD wCommand, BYTE bySecLevel)
{
    GMCommandLevelMap::iterator it = m_mapCommandLevel.find(wCommand);
    if (it == m_mapCommandLevel.end())
        return FALSE;
    return FindGMLevelByIP(bySecLevel) >= it->second;
}
