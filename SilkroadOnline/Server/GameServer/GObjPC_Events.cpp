#include "GameServer/GObjPC.h"

#include <string>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/ShardInfo.h"
#include "GameServer/EventArg.h"
#include "GameServer/GameRefDataLookup2.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GItemMonsterCapsule.h"
#include "GameServer/GSkillObject.h"
#include "GameServer/MainProcess.h"
#include "GameServer/Transaction.h"
#include "GameServer/GObjPC_Teleport.h"     // GObjPC_CheckTeleportLink
#include "GameServer/GObjPC_Calls.h"

// GObjPC_Events.cpp: the slots of CGObjPC that fire the events of the player (19 / 22 / 26 of
// the event handlers +0x40), the teleport of a player, the script mode, the ban to the default
// world and the buffs of the quest scripts (0x4EF120, 0x4EF480, 0x4F1190, 0x4F12B0, 0x4F1800,
// 0x4F1920).

namespace
{

// The event argument writes a BYTE as WriteDWORD writes a DWORD (the inlined code of the
// original: the capacity and the lock are asserted, the byte written anyway).
void EventArg_WriteBYTE(CGameEventArg& arg, BYTE byValue)
{
    if (arg.m_dwPos + 1 > arg.m_dwCapacity)
        BSAssertFail();
    if (arg.m_bLocked == 1)
        BSAssertFail();
    arg.m_bWritten = 1;
    arg.m_abData[arg.m_dwPos] = byValue;
    arg.m_dwPos += 1;
    arg.m_dwSize += 1;
}

// The ID of a reference skill (+4).
inline DWORD RefSkill_GetID(const RefSkill* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 4);
}

// The skill of the code name.
const RefSkill* PC_FindSkill(const char* pszCodeName)
{
    std::string strCodeName(pszCodeName, strlen(pszCodeName));
    return GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(), strCodeName);
}

} // namespace

// 419 (0x4EF120): event 22 of kind 1 with (the player, the BYTE, the DWORD) unless it is blocked.
int CGObjPC::vf419(DWORD dwArg1, DWORD dwArg2)
{
    if (m_EventHandlers.IsEventBlocked(1, 22))
        return TRUE;
    CGameEventArg arg;
    arg.WriteDWORD((DWORD)this);
    EventArg_WriteBYTE(arg, (BYTE)dwArg1);
    arg.WriteDWORD(dwArg2);
    return m_EventHandlers.Fire(1, 22, &arg);
}

// 309 (0x4EF480): after the base teleport (its result when it fails), the world hears event
// 0x10301 (the world, the JID, the target, the flag). A TELEPORT target then moves the player
// along the first link of the teleport (sub_513A70 checks it; a refused link answers 0xB05A):
// 0x300C 0x0C03 while teleporting standing still with +0xC04 unset, 0x0C04 while riding or
// trading, nothing for the thief gate of the temple on a teenage shard. 0.
int CGObjPC::UseTeleport(const DWORD* pTarget, int nFlag)
{
    int nResult = CGObjChar::UseTeleport(pTarget, nFlag);
    if (nResult)
        return nResult;

    GOBJ_POSITION pos;
    GetWorldID(&pos);
    DWORD dwEvent = 0x10301;
    CGameEventArg arg;
    DWORD dwJID = GetJID();
    arg.WriteDWORD(*(DWORD*)&pos);
    arg.WriteDWORD(dwJID);
    arg.WriteDWORD(pTarget[0]);
    EventArg_WriteBYTE(arg, (BYTE)nFlag);
    GetSingleton_CGameWorldMgr();
    GameWorld_RaiseEvent(*(DWORD*)&pos, &arg, &dwEvent);

    const std::string& strType = *(const std::string*)((const BYTE*)pTarget + 0x24);
    LPCSTR pszType = strType.c_str();
    if (CompareStringA(0x400, NORM_IGNORECASE | SORT_STRINGSORT, pszType, lstrlenA(pszType),
                       "TELEPORT", lstrlenA("TELEPORT")) != CSTR_EQUAL)
    {
        return 0;
    }

    WORD wError;
    if (GetTeleportState() && !*(DWORD*)((BYTE*)this + 0xC04) && !IsMoving())
    {
        wError = 0x0C03;
    }
    else if (GObjPC_GetRide(this) || m_COSManager.GetCart())
    {
        wError = 0x0C04;
    }
    else
    {
        DWORD dwTeleportID = pTarget[0x13];
        if (!dwTeleportID)
            BSAssertFail();
        const RefTeleportRow* pTeleport = (const RefTeleportRow*)DwordPtrMap_Find(
            (DwordPtrMap*)((BYTE*)GetSingleton_CGameReferenceData() + 0xB8), dwTeleportID);
        if (GetSingleton_CMainProcess()->m_ShardInfo.bTeenage == 1)
        {
            const std::string& strCodeName =
                *(const std::string*)((const BYTE*)pTeleport + 8);
            if (!Util_StrCmpNoCase(strCodeName.c_str(), "GATE_TEMPLE_THIEF_GATE"))
                return 0;
        }
        if (RefTeleport_GetLinkCount(pTeleport) != 1)
            BSAssertFail();
        const DWORD* pLink = (const DWORD*)Vector3C_Front(pTeleport);
        if (!pLink || !*pLink)
        {
            BSAssertFail();
            return 0;
        }
        WORD wResult = GObjPC_CheckTeleportLink(this, (const RefTeleLink*)pLink);
        if (wResult != 1)
        {
            GObjPC_SendError(this, 0xB05A, wResult);
            return 0;
        }
        if (!*pLink)
            BSAssertFail();
        GObjChar_4E0B50(this, *pLink, 1, 3, 0.01f, 1);   // flt_B45DF8
        return 0;
    }
    CMsg* pMsg = AllocMsgForPeer(0x300C);
    pMsg->WriteBytes(&wError, 2);
    SendMsgToPeer(pMsg);
    return 0;
}

// 190 (0x4F1190): nothing in a world the player may return to (sub_5F85A0); without a delay the
// player leaves the world (slot 183), otherwise he goes back after 1 .. 10 (sub_4E0B50, 6).
BOOL CGObjPC::BanToDefaultWorld(DWORD dwArg1)
{
    CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
    GOBJ_POSITION pos;
    if (GameWorldMgr_CanReturnTo(pMgr, *(const WORD*)GetWorldID(&pos)) == 1)
        return TRUE;
    DWORD dwDelay = dwArg1;
    if (!dwDelay)
        return LeaveWorldReq();
    if (dwDelay < 1)
        dwDelay = 1;
    else if (dwDelay >= 10)
        dwDelay = 10;
    GObjChar_4E0B50(this, 0, 2, 3, (float)dwDelay, 6);
    // The original returns what sub_4E0B50 leaves in eax.
    return FALSE;
}

// 196 (0x4F12B0): a player enters the script mode: event 26 of kind 1 (the player, the time)
// unless it is blocked, body mode 2 for the time, 0x3CA2 (the text, the time). 1; 0 for another
// object.
int CGObjPC::EnterScriptMode(DWORD dwArg1, DWORD dwArg2)
{
    if (!IsPC())
        return 0;
    if (!m_EventHandlers.IsEventBlocked(1, 26))
    {
        CGameEventArg arg;
        arg.WriteDWORD((DWORD)this);
        arg.WriteDWORD(dwArg2);
        m_EventHandlers.Fire(1, 26, &arg);
    }
    SetBodyMode(2, 0, (float)dwArg2, 0);
    CMsg* pMsg = AllocMsgForPeer(0x3CA2);
    *pMsg << (const char*)dwArg1;
    pMsg->WriteBytes(&dwArg2, 4);
    SendMsgToPeer(pMsg);
    return 1;
}

// 200 (0x4F1800): the buff of the skill (asserted to exist) starts again: a running one ends
// first. The second argument is not used.
BOOL CGObjPC::EngageBuffSkill(DWORD dwArg1, DWORD /*dwArg2*/)
{
    const RefSkill* pSkill = PC_FindSkill((const char*)dwArg1);
    if (!pSkill)
    {
        BSAssertFail();
        return FALSE;
    }
    BYTE* pBlock = (BYTE*)&m_SkillBlock;
    void* pBuff = SkillBlock_FindBuff(pBlock, RefSkill_GetID(pSkill), 0);
    if (pBuff)
        Buff_End(pBuff, 0);
    return GObjChar_59B8D0(pBlock, pSkill, 0, 0, 0);
}

// 204 (0x4F1920): the buff of the skill runs (0, asserted, without the skill).
int CGObjPC::IsActiveBuff(DWORD dwArg1)
{
    const RefSkill* pSkill = PC_FindSkill((const char*)dwArg1);
    if (!pSkill)
    {
        BSAssertFail();
        return 0;
    }
    return SkillBlock_FindBuff((BYTE*)&m_SkillBlock, RefSkill_GetID(pSkill), 0) != NULL;
}
