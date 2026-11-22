#include "SR_GameServer/GObjCOS_Mercenary.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/TimeSpan.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPoolT.h"
#include "SR_GameServer/LogBuilder.h"

BS_IMPLEMENT_RUNTIME_CLASS(CGObjCOS_Mercenary, NULL, NULL,
                           &CGObjCOS_Summoned::classCGObjCOS_Summoned)

// Pool 0xCD38A0 (ctor sub_4DA400, dtor sub_4DA4D0); sub_4D9650 is the getter.
GOBJCOS_IMPLEMENT_POOL(CGObjCOS_Mercenary, GObjPool_New1_2_3_5)

namespace
{

// flt_B462B0 (0x420C0000 in the binary): the value of every guild bonus parameter.
const float MERCENARY_GUILD_BONUS = 35.0f;

// The parameters of the guild bonus bits of slot 403: bit 0 four parameters 0x84 .. 0x87, bit 1
// 0x80 .. 0x83 (kind 0), bit 2 0x0B and 0x09, bit 3 0x03 and 0x19 (kind 1).
struct MERCENARY_BONUS
{
    BYTE    byBit;
    int     nKind;
    WORD    awID[4];
    int     nCount;
};

const MERCENARY_BONUS s_aBonus[] =
{
    { 1, 0, { 0x84, 0x85, 0x86, 0x87 }, 4 },
    { 2, 0, { 0x80, 0x81, 0x82, 0x83 }, 4 },
    { 4, 1, { 0x0B, 0x09, 0, 0 }, 2 },
    { 8, 1, { 0x03, 0x19, 0, 0 }, 2 },
};

} // namespace

CGObjCOS_Mercenary::CGObjCOS_Mercenary()
{
}

CGObjCOS_Mercenary::~CGObjCOS_Mercenary()
{
}

// CGObjCOS::Initialize (inlined in the original) and slot 403 (0) when it succeeds.
BOOL CGObjCOS_Mercenary::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                                    DWORD dwArg4, DWORD dwArg5)
{
    if (!CGObjCOS::Initialize(dwWorldLayer, dwGameID, pRecord, dwArg4, dwArg5))
        return FALSE;
    ApplyOwnerGuildBonus(FALSE);
    return TRUE;
}

void CGObjCOS_Mercenary::Release()
{
    CGObjCOS_Summoned::Release();
}

// Mode 1 as the other summoned classes but without the owner ID. Else CGObjNPC's, then the
// owner: guild name ("Unknown" without guild member or owner), job state (4 without owner),
// state block byte 0x0C, reference object ID and game ID (0 each without owner).
void CGObjCOS_Mercenary::WriteToStream(CByteStream* pStream, int nMode)
{
    if (nMode == 1)
    {
        WriteRecordAndInventory(pStream);
        return;
    }

    CGObjNPC::WriteToStream(pStream, nMode);
    std::string strGuild;
    strGuild.assign("Unknown", 7);
    BYTE byJobState = 4;
    BYTE byState0C = 0;
    DWORD dwRefObjID = 0;
    CGObjPC* pOwner = (CGObjPC*)m_pOwner;
    if (pOwner)
    {
        if (pOwner->m_pGuildMember)
            pOwner->GetGuildName(&strGuild);
        byJobState = pOwner->GetJobState();
        byState0C = pOwner->m_pLifeState[0x0C];
        dwRefObjID = pOwner->GetRefObjID();
    }
    pStream->WriteString(strGuild.c_str());
    pStream->Write<BYTE>(byJobState);
    pStream->Write<BYTE>(byState0C);
    pStream->Write<DWORD>(dwRefObjID);
    DWORD dwOwnerID = 0;
    if (m_pOwner)
        dwOwnerID = m_pOwner->m_dwGameID;
    pStream->Write<DWORD>(dwOwnerID);
}

// The rent end (RentEndTime of the COS record, seconds included) minus now; at 0 or less the
// owner logs operation 0x53 and releases the mercenary (reason 2), which forgets its owner.
void CGObjCOS_Mercenary::OnTick30s()
{
    if (!m_pOwner)
        return;
    CDateTime now = CDateTime::GetCurrent();
    const TIMESTAMP_STRUCT& end = ((CInstanceCOS*)m_pRecord)->RentEndTime;
    CDateTime timeEnd(end.year, end.month, end.day, end.hour, end.minute, end.second);
    if ((timeEnd - now).m_lSpan > 0)
        return;

    GetSingleton_CLogBuilder()->LogChar(NULL, (CGObjPC*)m_pOwner, 0x53, 1, 0);
    DWORD dwReason = 2;
    PC_ReleaseCOS(&dwReason, 1, 0, (CGObjPC*)m_pOwner, m_dwGameID);
    m_pOwner = NULL;
}

// The guild bonus bits of the owner (sub_4EA670): with bits, each set bit adds its parameters
// (key this, value 35); without bits and bRemoveWithout every parameter of this key is
// removed; the parameters are updated either way except for no bits without bRemoveWithout.
void CGObjCOS_Mercenary::ApplyOwnerGuildBonus(BOOL bRemoveWithout)
{
    BYTE byFlags = GObjPC_GetGuildMercenaryFlags((CGObjPC*)m_pOwner);
    if (!byFlags)
    {
        if (bRemoveWithout)
        {
            m_Param.RemoveFromAllAndNotify((DWORD)this);
            m_Param.Update();
        }
        return;
    }
    for (int i = 0; i < _countof(s_aBonus); ++i)
    {
        if (!(byFlags & s_aBonus[i].byBit))
            continue;
        for (int j = 0; j < s_aBonus[i].nCount; ++j)
            m_Param.Set(s_aBonus[i].awID[j], s_aBonus[i].nKind, (DWORD)this,
                        MERCENARY_GUILD_BONUS);
    }
    m_Param.Update();
}
