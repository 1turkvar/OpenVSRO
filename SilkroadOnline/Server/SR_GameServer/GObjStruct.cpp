#include "SR_GameServer/GObjStruct.h"

#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/FleaMarket.h"              // GObj_SendToRegion
#include "SR_GameServer/GameNet.h"                 // GameMsg_Alloc, ByteStream_WriteStdString
#include "SR_GameServer/GObjFactory.h"
#include "SR_GameServer/GObjPoolT.h"

// Pool 0xCD7D90 (ctor sub_52F270, exit function sub_52F340, CQue_CGObjStruct 0xAF7F0C).
CChunkAllocatorST<CGObjStruct> CGObjStruct::s_Pool(NULL, 0, 500, "CGObjStruct");

// sub_52EB20: the getter of the object factory (TypeID 4-1).
CGObj* GObjPool_New4_1()
{
    return GObjPool_New(CGObjStruct::s_Pool);
}

// ---------------------------------------------------------------------------------------------
// CGObjStruct

CGObjStruct::CGObjStruct()
{
    m_byLifeState = 0;
    m_by15D = 0;
    m_pLifeState = &m_byLifeState;
    m_by15E = 0;
    m_by15F = 1;
    m_dw160 = 0;
    m_dw164 = 0;
    m_strName.clear();
}

CGObjStruct::~CGObjStruct()
{
}

// CGObjStruct::vf00 (0x52ED40)
void CGObjStruct::Reset()
{
    CGObj::Reset();
    m_setInteraction.clear();
    m_by15E = 0;
    m_by15F = 1;
    m_dw160 = 0;
    m_dw164 = 0;
    m_strName.clear();
}

// CGObjStruct::vf214 (0x52EDA0)
void CGObjStruct::Release()
{
    CGObj::Release();
    m_byLifeState = 0;
    m_by15D = 0;
    m_Link.Unlink();
    m_by15E = 0;
    m_dw160 = 0;
    m_dw164 = 0;
    m_by15F = 1;
    m_strName.clear();
}

// CGObjStruct::vf213 (0x52EB60)
void CGObjStruct::FreeToPool(CGObj** ppObj)
{
    GObjPool_Delete(s_Pool, ppObj, "CGObjStruct");
}

BOOL CGObjStruct::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                             DWORD dwArg4, DWORD dwArg5)
{
    if (!CGObj::Initialize(dwWorldLayer, dwGameID, pRecord, dwArg4, dwArg5))
        return 0;
    const std::set<BYTE>& setKind = m_pRecord->m_pRefObj->TeleportFlags;
    for (std::set<BYTE>::const_iterator it = setKind.begin(); it != setKind.end(); ++it)
    {
        if (!HasAvailableInteraction(*it))
            m_setInteraction.insert(*it);                               // sub_486FE0
    }
    m_Link.Link();
    return 1;
}

BOOL CGObjStruct::EnterWorld(DWORD dwWorldRegion, GOBJ_PLACE place, GOBJ_PLACE place2, float f,
                             DWORD dwFlag)
{
    if (!CGObj::EnterWorld(dwWorldRegion, place, place2, f, dwFlag))
    {
        BSAssertFail();
        return 0;
    }
    if ((BYTE)dwFlag != 1)
        BSAssertFail();
    if (!RefTypeID_Is(m_pRecord->m_pRefObj->TypeID, 0, 4, 1, 2))
        m_WorldContext.m_fY = place.y;
    return 1;
}

void CGObjStruct::WriteToStream(CByteStream* pStream, int nMode)
{
    if (!m_pRecord)
    {
        BSAssertFail();
        if (!m_pRecord)
            return;
    }
    m_pRecord->Write(pStream, nMode);
    WriteStateToStream(pStream, nMode);                                 // slot 293
    BYTE byLife1 = m_pLifeState[1];
    pStream->Write<BYTE>(m_pLifeState[0]);
    pStream->Write<BYTE>(byLife1);
    if (m_by15F == 6)
    {
        DWORD dw164 = m_dw164;
        pStream->Write<BYTE>(m_by15E);
        pStream->Write<BYTE>(6);
        ByteStream_WriteStdString(pStream, m_strName);
        pStream->Write<DWORD>(dw164);
    }
    else
    {
        DWORD dw164 = m_dw164;
        DWORD dw160 = m_dw160;
        BYTE by15F = m_by15F;
        pStream->Write<BYTE>(m_by15E);
        pStream->Write<BYTE>(by15F);
        pStream->Write<DWORD>(dw160);
        pStream->Write<DWORD>(dw164);
    }
}

int CGObjStruct::vf298(BYTE byValue)
{
    if (byValue == vf232())
        return (int)(((DWORD_PTR)m_pLifeState & ~(DWORD_PTR)0xFF) | byValue);
    SendStateChange(16, byValue);
    return CGObj::vf298(byValue);
}

void CGObjStruct::SendStateChange(BYTE byKind, BYTE byValue)
{
    CMsg* pMsg = GameMsg_Alloc(0x351E);
    pMsg->WriteBytes(&m_dwGameID, 4);
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&byValue, 1);
    GObj_SendToRegion((CGObjChar*)this, pMsg);
}

// ---------------------------------------------------------------------------------------------
// The slots 300 .. 304 (GS45)

void CGObjStruct::SetStructInfo(BYTE by15E, BYTE by15F, DWORD dw160, DWORD dw164,
                                const char* pszName)
{
    m_by15E = by15E;
    m_by15F = by15F;
    m_dw160 = dw160;
    m_dw164 = dw164;
    m_strName.assign(pszName, strlen(pszName));
}

BYTE CGObjStruct::GetByte15E()
{
    return m_by15E;
}

BYTE CGObjStruct::GetByte15F()
{
    return m_by15F;
}

DWORD CGObjStruct::GetDword160()
{
    return m_dw160;
}

DWORD CGObjStruct::GetDword164()
{
    return m_dw164;
}

// sub_64A890
BOOL GObjStruct_DetachTeleportByCodeName(DWORD dwWorldID, const std::string& strCodeName)
{
    typedef CClassLink<CGObjStruct> StructLink;
    for (StructLink* pLink = StructLink::IterFirst(); pLink; pLink = StructLink::IterNext())
    {
        CGObjStruct* pStruct = (CGObjStruct*)((BYTE*)pLink - FIELD_OFFSET(CGObjStruct, m_Link));
        if (!pStruct->IsStruct())
            continue;
        GOBJ_POSITION pos;
        if (*(const DWORD*)pStruct->GetWorldID(&pos) != dwWorldID)
            continue;
        const char* pszName = strCodeName.c_str();
        const char* pszCodeName = pStruct->GetCodeName();
        int nNameLen = lstrlenA(pszName);
        int nCodeNameLen = lstrlenA(pszCodeName);
        if (CompareStringA(0x400, 0x10001, pszCodeName, nCodeNameLen, pszName, nNameLen) ==
            CSTR_EQUAL)
        {
            pStruct->DetachCustomTeleportCapability();
            return TRUE;
        }
    }
    return FALSE;
}
