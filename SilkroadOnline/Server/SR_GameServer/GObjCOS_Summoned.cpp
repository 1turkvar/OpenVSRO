#include "SR_GameServer/GObjCOS_Summoned.h"

#include "BSLib/BSDebug.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/CmdSrcNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GStorageOP.h"

BS_IMPLEMENT_RUNTIME_CLASS(CGObjCOS_Summoned, NULL, NULL, &CGObjCOS::classCGObjCOS)

// ---------------------------------------------------------------------------------------------
// CGObjCOS (GS32's class): slot 212 lies in this dump.

// CGObjCOS::vf212 (0x4D9520): CGObjNPC::Initialize; then the owner of the ID +0x4C of the spawn
// argument (asserted without argument or ID) must be a player (else asserted and cleared);
// then slots 346 (1) and 215.
BOOL CGObjCOS::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                          DWORD dwArg4, DWORD dwArg5)
{
    if (!CGObjNPC::Initialize(dwWorldLayer, dwGameID, pRecord, dwArg4, dwArg5))
        return FALSE;
    if (!dwArg5 || !*(DWORD*)(dwArg5 + 0x4C))
    {
        BSAssertFail();
        return FALSE;
    }
    m_pOwner = Game_FindObjectByID(*(DWORD*)(dwArg5 + 0x4C));
    if (!m_pOwner || !GObj_Cast(m_pOwner)->IsPC())
    {
        BSAssertFail();
        m_pOwner = NULL;
        return FALSE;
    }
    LoadRefParams(1);
    PostInitialize();
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// CGObjCOS_Summoned

CGObjCOS_Summoned::CGObjCOS_Summoned()
{
}

CGObjCOS_Summoned::~CGObjCOS_Summoned()
{
}

void CGObjCOS_Summoned::Reset()
{
    CGObjCOS::Reset();
}

void CGObjCOS_Summoned::Release()
{
    CGObjCOS::Release();
}

int CGObjCOS_Summoned::SendOwnerEvent(DWORD dwKind)
{
    DWORD adwArg[2];
    adwArg[0] = dwKind;
    adwArg[1] = GObj_Cast(m_pOwner)->m_dwGameID;
    return m_pCmdSource->OnEvent(11, (DWORD)adwArg, 0);
}

int CGObjCOS_Summoned::FollowOwner()
{
    if (m_pCmdSource && m_pOwner)
        return SendOwnerEvent(2);
    BSAssertFail();
    return SetLifeState(3, 0xFF, 0.0f);
}

void CGObjCOS_Summoned::WriteRecordAndInventory(CByteStream* pStream)
{
    pStream->Write<DWORD>(m_dwGameID);
    m_pRecord->Write(pStream, 1);
    GStorage_WriteToStream(&m_Inventory, pStream, 1);
}

void CGObjCOS_Summoned::WriteToStreamWithOwner(CByteStream* pStream, int nMode)
{
    if (nMode == 1)
        WriteRecordAndInventory(pStream);
    else
        CGObjNPC::WriteToStream(pStream, nMode);
    DWORD dwOwnerID = 0;
    if (m_pOwner)
        dwOwnerID = GObj_Cast(m_pOwner)->m_dwGameID;
    pStream->Write<DWORD>(dwOwnerID);
}

// The original returns what the assert or Despawn leave in eax; 0 here.
int CGObjCOS_Summoned::DieAndNotifyOwner()
{
    if (!m_pOwner)
    {
        BSAssertFail();
        return 0;
    }
    GObj_Cast(m_pOwner)->RaiseEvent2(0x19, 0, this);
    CGObjChar::Despawn();
    return 0;
}
