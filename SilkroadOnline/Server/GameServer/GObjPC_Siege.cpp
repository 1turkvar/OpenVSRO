// GObjPC_Siege.cpp: the fortress war requests of a player (part 43): the siege NPC request
// (0xB05E), the jobs of the GM command 32 and the fortress teleport (0xB05D).

#include "GameServer/GObjPC_Siege.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "GameServer/AsyncJob.h"            // AJPointRecord_Get48
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"     // GObjPC_SendError, GObjChar_HasEntry
#include "GameServer/GItemExpendable.h"     // GObjPC_RegisterTimedJob
#include "GameServer/GItemExpendableUse.h"  // GameWorldMgr_Sub5F6C90
#include "GameServer/GObjChar.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPC_Jobs.h"         // GObjPC_FindInteractionNPC
#include "GameServer/GObjPC_Requests.h"     // GObjChar_HasInteraction

namespace
{

const WORD MSG_FORTRESS_TELEPORT_ACK    = 0xB05D;
const WORD MSG_SIEGE_NPC_ACK            = 0xB05E;

const WORD SIEGE_ERROR_INTERACTION      = 3;
const WORD SIEGE_ERROR_KIND             = 5;
const WORD FORTRESS_ERROR_STRUCT        = 2;
const WORD FORTRESS_ERROR_FORTRESS      = 3;
const WORD FORTRESS_ERROR_TIMED_JOB     = 0x7C08;
const WORD FORTRESS_ERROR_WORLD         = 0x7C09;

// The timed job of the fortress teleport: kind 2, ID 5, 600 seconds.
const int TIMED_JOB_KIND                = 2;
const DWORD TIMED_JOB_FORTRESS_TELEPORT = 5;
const DWORD FORTRESS_TELEPORT_TIME      = 600;

// The kinds the jump table of sub_519E60 handles outside the job table.
const BYTE SIEGE_KIND_CHECK_ONLY        = 9;
const BYTE SIEGE_KIND_BY_ID_A           = 22;
const BYTE SIEGE_KIND_BY_ID_B           = 23;
const BYTE SIEGE_KIND_COUNT             = 33;

// One case of the jump table: the interaction the NPC must offer and the job.
struct SIEGE_NPC_CASE
{
    BYTE            byInteraction;
    SIEGE_NPC_JOB   pfnJob;
};

const SIEGE_NPC_CASE s_aSiegeCase[SIEGE_KIND_COUNT] =
{
    { 23, SiegeFortressMgr_Sub62F4E0 },     // 0
    { 23, SiegeFortressMgr_Sub62F640 },     // 1
    { 23, SiegeFortressMgr_Sub62F7C0 },     // 2
    { 23, SiegeFortressMgr_Sub632020 },     // 3
    { 23, SiegeFortressMgr_Sub632100 },     // 4
    { 23, SiegeFortressMgr_Sub6322A0 },     // 5
    { 24, SiegeFortressMgr_Sub633610 },     // 6
    { 24, SiegeFortressMgr_Sub633910 },     // 7
    { 24, SiegeFortressMgr_Sub633C40 },     // 8
    { 25, NULL },                           // 9 (the interaction test only)
    { 25, SiegeFortressMgr_Sub6341B0 },     // 10
    { 25, SiegeFortressMgr_Sub634350 },     // 11
    { 25, SiegeFortressMgr_Sub634950 },     // 12
    { 26, SiegeFortressMgr_Sub6324A0 },     // 13
    { 26, SiegeFortressMgr_Sub632660 },     // 14
    { 26, SiegeFortressMgr_Sub632E50 },     // 15
    { 26, SiegeFortressMgr_Sub633170 },     // 16
    { 27, SiegeFortressMgr_Sub632580 },     // 17
    { 27, SiegeFortressMgr_Sub632A50 },     // 18
    { 27, SiegeFortressMgr_Sub632FE0 },     // 19
    { 27, SiegeFortressMgr_Sub6333C0 },     // 20
    { 31, SiegeFortressMgr_Sub634C90 },     // 21
    { 0, NULL },                            // 22 (by game ID)
    { 0, NULL },                            // 23 (by game ID)
    { 25, SiegeFortressMgr_Sub634850 },     // 24
    { 23, SiegeFortressMgr_Sub62F940 },     // 25
    { 23, SiegeFortressMgr_Sub62FA80 },     // 26
    { 23, SiegeFortressMgr_Sub62FD50 },     // 27
    { 23, SiegeFortressMgr_Sub62FE70 },     // 28
    { 23, SiegeFortressMgr_Sub6301A0 },     // 29
    { 23, SiegeFortressMgr_Sub630450 },     // 30
    { 23, SiegeFortressMgr_Sub630760 },     // 31
    { 40, SiegeFortressMgr_Sub630AC0 },     // 32
};

inline CSiegeFortressMgr* AssertedSiegeMgr()
{
    if (!g_pSiegeFortressMgr)
        BSAssertFail();
    return g_pSiegeFortressMgr;
}

} // namespace

void GObjPC_OnSiegeNPCReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
    CGObjChar* pNPC = NULL;
    WORD wResult;
    if (byKind != SIEGE_KIND_BY_ID_A && byKind != SIEGE_KIND_BY_ID_B)
    {
        CGObjChar* pFound = NULL;
        wResult = GObjPC_FindInteractionNPC(pPC, &pFound, dwGameID);
        if (wResult != 1)
            goto refused;
        pNPC = pFound;
    }
    if (byKind >= SIEGE_KIND_COUNT)
    {
        wResult = SIEGE_ERROR_KIND;
        goto refused;
    }
    if (byKind == SIEGE_KIND_BY_ID_A)
    {
        SiegeFortressMgr_Sub633EC0(GetSingleton_CSiegeFortressMgr(), pPC, pMsg, dwGameID);
        return;
    }
    if (byKind == SIEGE_KIND_BY_ID_B)
    {
        SiegeFortressMgr_Sub634020(GetSingleton_CSiegeFortressMgr(), pPC, pMsg, dwGameID);
        return;
    }
    {
        const SIEGE_NPC_CASE& entry = s_aSiegeCase[byKind];
        if (!GObjChar_HasInteraction(pNPC, entry.byInteraction))
        {
            wResult = SIEGE_ERROR_INTERACTION;
            goto refused;
        }
        CSiegeFortressMgr* pMgr = GetSingleton_CSiegeFortressMgr();
        if (byKind == SIEGE_KIND_CHECK_ONLY)
            return;
        entry.pfnJob(pMgr, pPC, pMsg, pNPC);
        return;
    }

refused:
    pMsg->SkipRemaining();
    {
        CMsg* pAck = pPC->AllocMsgForPeer(MSG_SIEGE_NPC_ACK);
        BYTE byFailed = 2;
        pAck->WriteBytes(&byKind, 1);
        pAck->WriteBytes(&byFailed, 1);
        pAck->WriteBytes(&wResult, 2);
        pPC->SendMsgToPeer(pAck);
    }
}

int GObjPC_RunSiegeGMJob(CGObjPC* pPC, CMsg* pMsg, BYTE byKind)
{
    switch (byKind)
    {
    case 10:
        return SiegeFortressMgr_Sub6341B0(AssertedSiegeMgr(), pPC, pMsg, NULL);
    case 11:
        return SiegeFortressMgr_Sub634350(AssertedSiegeMgr(), pPC, pMsg, NULL);
    case 12:
        return SiegeFortressMgr_Sub634950(AssertedSiegeMgr(), pPC, pMsg, NULL);
    case 21:
        return SiegeFortressMgr_Sub634E30(AssertedSiegeMgr(), pPC, pMsg, pPC);
    default:
        return 0;
    }
}

void GObjPC_OnFortressTeleportReq(CGObjPC* pPC, CMsg* pMsg)
{
    WORD wResult = 1;
    DWORD dwID = pMsg->ReadForwardOnly<DWORD>();
    WORD wWorld = 0;
    WORD wRegion = 0;
    float afPos[3];
    const BYTE* pStruct;
    if (!SiegeFortressMgr_Sub635370(AssertedSiegeMgr(), dwID, &wResult, pPC))
        goto refused;
    {
        WORD wFortressID = (WORD)SiegeFortressMgr_Sub6353A0(AssertedSiegeMgr(), dwID);
        if (!wFortressID)
        {
            wResult = FORTRESS_ERROR_FORTRESS;
            goto refused;
        }
        if (!g_pGameReferenceData)
            BSAssertFail();
        pStruct = GameReferenceData_PickFortressStruct(g_pGameReferenceData, wFortressID, 2, 0);
        if (!pStruct)
        {
            wResult = FORTRESS_ERROR_STRUCT;
            goto refused;
        }
    }
    {
        if (!g_pGameWorldMgr)
            BSAssertFail();
        CGameWorldMgr* pWorldMgr = g_pGameWorldMgr;
        GOBJ_POSITION pos;
        if (GameWorldMgr_Sub5F6C90(pWorldMgr, *(const DWORD*)pPC->GetWorldID(&pos)))
        {
            wResult = FORTRESS_ERROR_WORLD;
            goto refused;
        }
    }
    if (GObjChar_HasEntry(pPC, TIMED_JOB_KIND, TIMED_JOB_FORTRESS_TELEPORT))
    {
        wResult = FORTRESS_ERROR_TIMED_JOB;
        goto refused;
    }
    if (!GObjPC_RegisterTimedJob(pPC, TIMED_JOB_KIND, TIMED_JOB_FORTRESS_TELEPORT,
                                 FORTRESS_TELEPORT_TIME, 0, 0, 0, 0, 0, 0, 0))
        BSAssertFail();
    {
        DWORD dwRegion = 0;
        WORD wPointWorld = 0;
        AJPointRecord_Get48((const AJ_POINT_RECORD*)pStruct, afPos, &wRegion, &wPointWorld);
        dwRegion = wRegion;
        wWorld = wPointWorld;
        DWORD dwWorldRegion = MAKELONG(wWorld, 1);
        pPC->MoveTo(&dwWorldRegion, (WORD)dwRegion, afPos[0], afPos[1], afPos[2], 2);
    }
    return;

refused:
    pMsg->SkipRemaining();
    {
        CMsg* pAck = pPC->AllocMsgForPeer(MSG_FORTRESS_TELEPORT_ACK);
        BYTE byFailed = 2;
        pAck->WriteBytes(&byFailed, 1);
        pAck->WriteBytes(&wResult, 2);
        pPC->SendMsgToPeer(pAck);
    }
}
