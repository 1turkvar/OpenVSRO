#include "GameServer/GObjPC_Teleport.h"

#include <list>
#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/AQCharData.h"          // GObjPC_GetGuildID
#include "GameServer/GameExtern.h"          // GameReferenceData_FindObj
#include "GameServer/GameInstance.h"        // GameReferenceData_FindWorldRef, GameWorld_MakeKey
#include "GameServer/GameMath.h"
#include "GameServer/GameRefDataLookup2.h"  // RefTeleport_GetLinkCount / _GetLink
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GItem.h"
#include "GameServer/GItemExpendableUse.h"  // GameWorldMgr_CreateInstanceWorld
#include "GameServer/GObjNPCNPC.h"          // SiegeFortressMgr_Sub6353F0 / _Sub635440
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPCState.h"         // GObjPC_GetTeleportPoint
#include "GameServer/GObjPC_TailHelpers.h"
#include "GameServer/LogBuilder.h"

namespace
{

const WORD MSG_TELEPORT_ANSWER = 0xB05A;

// The kinds of the request.
enum
{
    TELEPORT_KIND_TOWN      = 1,
    TELEPORT_KIND_LINK      = 2,
    TELEPORT_KIND_SPAWN     = 3,
    TELEPORT_KIND_RETURN    = 5
};

// The errors of the answer.
const WORD TELEPORT_ERROR_INVALID           = 2;
const WORD TELEPORT_ERROR_FAILED            = 3;
const WORD TELEPORT_ERROR_NO_GOLD           = 0x1C07;
const WORD TELEPORT_ERROR_UNKNOWN_KIND      = 0x1C0F;
const WORD TELEPORT_ERROR_HAS_CART          = 0x1C10;
const WORD TELEPORT_ERROR_CART_TOO_FAR      = 0x1C13;
const WORD TELEPORT_ERROR_TELEPORTING       = 0x1C14;
const WORD TELEPORT_ERROR_STRUCT_IN_WORLD   = 0x1C16;
const WORD TELEPORT_ERROR_BLOCKED           = 0x1C17;
const WORD TELEPORT_ERROR_TRIJOB            = 0x1C18;
const WORD TELEPORT_ERROR_FORTRESS          = 0x1C1D;
const WORD TELEPORT_ERROR_LEVEL             = 0x1C20;
const WORD TELEPORT_ERROR_NO_RETURN_POINT   = 0x1C21;
const WORD TELEPORT_ERROR_NOT_ALLOWED       = 0x1C2F;
const WORD TELEPORT_ERROR_WORLD_REFUSED     = 0x1C31;

// The interaction filters of the target (a NPC of the NPC kind / another object).
const DWORD TELEPORT_FILTER_NPCNPC = 0x146;
const DWORD TELEPORT_FILTER_OTHER = 0x30;

// The job block of QB_IsBlocked, the levels without a fee, the cart distance.
const DWORD QB_BLOCK_TELEPORT = 0x40000;
const BYTE TELEPORT_FREE_LEVEL = 20;
const BYTE TELEPORT_FREE_LEVEL2 = 10;
const double TELEPORT_MAX_CART_DISTANCE = 1000.0;

// The inventory slot of the job suit; the move mode of a teleport.
const int INVENTORY_SLOT_JOB_SUIT = 8;
const int MOVE_MODE_TELEPORT = 2;

// The answer of a refused request: the rest of the request is skipped first.
void SendTeleportError(CGObjPC* pPC, CMsg* pMsg, WORD wError)
{
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, MSG_TELEPORT_ANSWER, wError);
}

// The end of a teleport: the log, the event of the request and the answer 1.
void SendTeleportDone(CGObjPC* pPC, BYTE byKind, DWORD dwTargetID)
{
    GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 11, 3, 0);
    pPC->RaiseEvent2(0x26, byKind, (void*)dwTargetID);
    CMsg* pAnswer = pPC->AllocMsgForPeer(MSG_TELEPORT_ANSWER);
    BYTE byResult = 1;
    *pAnswer << byResult;
    pPC->SendMsgToPeer(pAnswer);
}

// The code name of the target teleport of a link.
inline const char* TeleLink_GetTargetName(const RefTeleLink* pLink)
{
    return pLink->pTargetTeleport->CodeName128.c_str();
}

// The region (+0x84) and the position (+0x88) of an object.
inline const WORD* Obj_Region(const void* pObj)
{
    return (const WORD*)((const BYTE*)pObj + 0x84);
}
inline const float* Obj_Pos(const void* pObj)
{
    return (const float*)((const BYTE*)pObj + 0x88);
}

// The members (+4 their JID) of the party list +0x14.
typedef std::list<BYTE*> PartyMemberList;

} // namespace

void __stdcall GObjPC_OnTeleportRequest(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID;
    BYTE byKind = 0;
    *pMsg >> dwTargetID;
    *pMsg >> byKind;

    CGObjChar* pNPC = Game_FindObjectByID(dwTargetID);
    if (!pNPC)
        return;

    DWORD dwFilter = pNPC->IsNPCNPC() ? TELEPORT_FILTER_NPCNPC : TELEPORT_FILTER_OTHER;
    if (pPC->GetTeleportState())
    {
        SendTeleportError(pPC, pMsg, TELEPORT_ERROR_TELEPORTING);
        return;
    }
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pNPC, dwFilter);
    if (wResult != 1)
    {
        SendTeleportError(pPC, pMsg, wResult);
        return;
    }
    if (!pNPC->HasAnyInteraction_8_28_9_30())
    {
        SendTeleportError(pPC, pMsg, TELEPORT_ERROR_FAILED);
        return;
    }

    switch (byKind)
    {
    case TELEPORT_KIND_TOWN:
        if (pPC->IHaveCart() == 1)
        {
            SendTeleportError(pPC, pMsg, TELEPORT_ERROR_HAS_CART);
            return;
        }
        GObjChar_ReturnToTown(pPC, 0);
        SendTeleportDone(pPC, byKind, dwTargetID);
        return;

    case TELEPORT_KIND_LINK:
        {
            if (pPC->QB_IsBlocked(QB_BLOCK_TELEPORT) && pNPC->IsStruct())
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_BLOCKED);
                return;
            }
            if (pPC->IHaveCart())
            {
                // BUG(GS-733): without the cart object the distance of an unset vector is used.
                float vOffset[3];
                CGObjCOS* pCart = pPC->m_COSManager.GetCart();
                if (pCart)
                    Region_GetOffsetChecked(vOffset, Obj_Pos(pCart), Obj_Pos(pPC),
                                            Obj_Region(pPC), Obj_Region(pCart));
                if (Vec3_Length(vOffset) > TELEPORT_MAX_CART_DISTANCE)
                {
                    SendTeleportError(pPC, pMsg, TELEPORT_ERROR_CART_TOO_FAR);
                    return;
                }
            }

            DWORD dwLinkID;
            *pMsg >> dwLinkID;
            RefTeleLink* pLink = pNPC->FindTeleportLink(dwLinkID);
            if (!pLink || !pLink->pTargetTeleport)
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_INVALID);
                return;
            }
            if (!Util_StrCmpNoCase(TeleLink_GetTargetName(pLink), "GATE_TD"))
            {
                if (pPC->QB_IsBlocked(QB_BLOCK_TELEPORT))
                {
                    SendTeleportError(pPC, pMsg, TELEPORT_ERROR_BLOCKED);
                    return;
                }
                BYTE byJob = TrijobBlock_GetType(&pPC->m_Trijob);
                if (byJob == 3 || byJob == 1)
                {
                    SendTeleportError(pPC, pMsg, TELEPORT_ERROR_TRIJOB);
                    return;
                }
            }
            wResult = GObjPC_CheckTeleportLink(pPC, pLink);
            if (wResult != 1)
            {
                SendTeleportError(pPC, pMsg, wResult);
                return;
            }

            // The fee: none up to level 20, plus the fortress tax of the teleport.
            DWORD dwFee = pLink->Fee;
            if (pPC->GetMaxLevel() <= TELEPORT_FREE_LEVEL)
                dwFee = 0;
            if (pPC->GetMaxLevel() <= TELEPORT_FREE_LEVEL2)
                dwFee = 0;
            if (pNPC->HasFortressID())
            {
                DWORD dwGuildID = GObjPC_GetGuildID(pPC);
                dwFee += (DWORD)GObj_GetFortressTax(pNPC, dwGuildID, dwFee);
            }
            if (((CInstancePC*)pPC->m_pRecord)->RemainGold < (__int64)dwFee)
            {
                pMsg->SkipRemaining();
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_NO_GOLD);
                return;
            }

            if (!pLink->pTargetTeleport)
                BSAssertFail();
            float vPos[3] = { 0.0f, 0.0f, 0.0f };
            WORD wWorldID = 0;
            WORD wRegionID = 0;
            DWORD dwWorld = 0;
            DWORD dwRegion = 0;
            GObjPC_GetTeleportPoint(pLink->pTargetTeleport, (WORD*)&dwRegion, vPos,
                                    (WORD*)&dwWorld);
            wWorldID = (WORD)dwWorld;
            wRegionID = (WORD)dwRegion;
            DWORD dwKey = MAKELONG(wWorldID, 1);

            if (GameWorldMgr_IsSiegeWorld(GetSingleton_CGameWorldMgr(), LOWORD(dwKey)))
            {
                DWORD dwFortressID =
                    GameWorldMgr_OnLoginInSiegeWorld(GetSingleton_CGameWorldMgr(), LOWORD(dwKey));
                RefTeleportRow* pTeleport = (RefTeleportRow*)DwordPtrMap_Find(
                    (DwordPtrMap*)((BYTE*)GetSingleton_CGameReferenceData() + 0xB8), dwLinkID);
                if (!pTeleport || !pTeleport->pAssocRefObj)
                {
                    SendTeleportError(pPC, pMsg, TELEPORT_ERROR_INVALID);
                    return;
                }
                WORD wTypeID = pTeleport->pAssocRefObj->TypeID;
                if (TypeID_Is4_1_1_1(&wTypeID))
                {
                    if (!SiegeFortressMgr_CanPassGate(dwFortressID,
                                                      GetSingleton_CSiegeFortressMgr(), pPC,
                                                      &wResult))
                    {
                        SendTeleportError(pPC, pMsg, wResult);
                        return;
                    }
                }
                else if (!SiegeFortressMgr_Sub6353F0(GetSingleton_CSiegeFortressMgr(),
                                                     dwFortressID, GObjPC_GetGuildID(pPC)) &&
                         !SiegeFortressMgr_Sub635440(GetSingleton_CSiegeFortressMgr(),
                                                     dwFortressID, GObjPC_GetGuildID(pPC)))
                {
                    SendTeleportError(pPC, pMsg, TELEPORT_ERROR_FORTRESS);
                    return;
                }
            }
            else
            {
                WORD awNPCPos[4];
                pNPC->GetPosInfo(awNPCPos);
                GOBJ_POSITION pos;
                if (((pPC->GetWorldID(&pos)->wGameWorldID == 1 && LOWORD(dwKey) == 1) ||
                     awNPCPos[0] == 0x8002) &&
                    pPC->m_pLifeState[0x0C] == 2 && pNPC->IsStruct())
                {
                    SendTeleportError(pPC, pMsg, TELEPORT_ERROR_STRUCT_IN_WORLD);
                    return;
                }
            }

            CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), wWorldID);
            if (!pWorld)
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_INVALID);
                return;
            }
            DWORD dwInstance = 0;
            DWORD dwEntry = GameWorld_CheckEnter(pWorld, pPC, 0);
            if ((WORD)dwEntry == 1)
            {
                switch (GameWorld_GetEntryKind(pWorld, pPC, &dwInstance))
                {
                case 1:
                    dwKey = MAKELONG(*(const WORD*)GameWorld_GetRef(pWorld), (WORD)dwInstance);
                    break;
                case 3:
                    dwEntry = GameWorld_CreateEntry(pWorld, pPC, &dwInstance);
                    if ((WORD)dwEntry == 15)
                    {
                        LogPrintf(0x2000000, "CREATE GAMEWORLD SUCCESSED!!!");
                        return;
                    }
                    if ((WORD)dwEntry == 1)
                        dwKey = GameWorld_MakeKey(*(const WORD*)GameWorld_GetRef(pWorld),
                                                  (WORD)dwInstance);
                    break;
                case 30:
                    SendTeleportError(pPC, pMsg, TELEPORT_ERROR_WORLD_REFUSED);
                    return;
                default:
                    BSAssertFail();
                    SendTeleportError(pPC, pMsg, TELEPORT_ERROR_INVALID);
                    return;
                }
            }
            if ((WORD)dwEntry != 1)
            {
                GetSingleton_CGameWorldMgr();
                GameWorldMgr_ToErrorCode(&wResult, &dwEntry);
                SendTeleportError(pPC, pMsg, wResult);
                return;
            }

            // The job gates of the temple need the job suit.
            if (!Util_StrCmpNoCase(TeleLink_GetTargetName(pLink),
                                   "GATE_TEMPLE_MERCHANT_HUNTER_GATE"))
            {
                CGItem* pSuit = pPC->m_Inventory.GetItem(INVENTORY_SLOT_JOB_SUIT);
                if (!pSuit || (pSuit->IsJobSuitType3() != 1 && pSuit->IsTraderSuit() != 1))
                {
                    SendTeleportError(pPC, pMsg, TELEPORT_ERROR_NOT_ALLOWED);
                    return;
                }
            }
            else if (!Util_StrCmpNoCase(TeleLink_GetTargetName(pLink), "GATE_TEMPLE_THIEF_GATE"))
            {
                CGItem* pSuit = pPC->m_Inventory.GetItem(INVENTORY_SLOT_JOB_SUIT);
                if (!pSuit || !pSuit->IsJobSuitType2())
                {
                    SendTeleportError(pPC, pMsg, TELEPORT_ERROR_NOT_ALLOWED);
                    return;
                }
            }

            const BYTE* pInstance = (const BYTE*)GameWorld_GetInstance(pWorld, HIWORD(dwKey));
            if (!pInstance)
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_INVALID);
                return;
            }
            if (*(const DWORD*)(pInstance + 0x6C) == 1)
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_NOT_ALLOWED);
                return;
            }
            if (pPC->MoveTo(&dwKey, wRegionID, vPos[0], vPos[1], vPos[2], MOVE_MODE_TELEPORT) != 1)
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_FAILED);
                return;
            }

            // The fee (not for GATE_TD): the part above the link's fee goes to the fortress.
            if (Util_StrCmpNoCase(TeleLink_GetTargetName(pLink), "GATE_TD"))
            {
                if (pNPC->HasFortressID() && pLink->Fee < dwFee)
                    GObj_AddFortressTax(pNPC, (__int64)(dwFee - pLink->Fee));
                pPC->OffsetGold(-(__int64)dwFee, 7, 1, 0);
            }
            SendTeleportDone(pPC, byKind, dwTargetID);
            return;
        }

    case TELEPORT_KIND_SPAWN:
        {
            if (pPC->HasAvailableInteraction(0x1C) == 1)
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_FAILED);
                return;
            }
            if (pPC->QB_IsBlocked(QB_BLOCK_TELEPORT))
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_BLOCKED);
                return;
            }
            if (pPC->IHaveCart() == 1)
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_HAS_CART);
                return;
            }
            const GOBJ_SPAWN_INFO* pSpawnInfo = &pNPC->m_SpawnInfo;
            if (!pSpawnInfo->Check(pPC))
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_NOT_ALLOWED);
                return;
            }
            BYTE byPoint = 0;
            *pMsg >> byPoint;
            DWORD dwKey = MAKELONG(1, 1);
            DWORD dwRegion = 0;
            float vPos[3];
            if (!pSpawnInfo->GetTarget(byPoint, pPC, (WORD*)&dwKey, (WORD*)&dwRegion, vPos))
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_INVALID);
                return;
            }

            const RefObjCommon* pRefObj = (const RefObjCommon*)GameReferenceData_FindObj(
                GetSingleton_CGameReferenceData(), pNPC->GetRefObjID());
            // BUG(GS-735): the world of the target is not checked for NULL.
            CGameWorld* pWorld =
                GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), LOWORD(dwKey));
            DWORD dwEntry = GameWorld_CheckEnter(pWorld, pPC, HIWORD(dwKey));
            if ((WORD)dwEntry != 1)
            {
                GetSingleton_CGameWorldMgr();
                GameWorldMgr_ToErrorCode(&wResult, &dwEntry);
                SendTeleportError(pPC, pMsg, wResult);
                return;
            }

            // The instance world of the first link with RunTimeTeleportMethod 1.
            if (pRefObj && pRefObj->pTeleport)
            {
                int nLinks = RefTeleport_GetLinkCount(pRefObj->pTeleport);
                RefTeleLink* pLink = NULL;
                for (int i = 0; i < nLinks; ++i)
                {
                    pLink = RefTeleport_GetLink(pRefObj->pTeleport, i);
                    if (pLink && pLink->pTargetTeleport && pLink->RunTimeTeleportMethod == 1)
                        break;
                }
                if (nLinks > 0 && pLink)
                {
                    // BUG(GS-736): without a matching link the last link is checked.
                    wResult = GObjPC_CheckTeleportLink(pPC, pLink);
                    if (wResult != 1)
                    {
                        SendTeleportError(pPC, pMsg, wResult);
                        return;
                    }
                    if (pLink->RunTimeTeleportMethod == 1)
                    {
                        WORD wWorldID = LOWORD(dwKey);
                        const BYTE* pWorldRef = GameReferenceData_FindWorldRef(
                            GetSingleton_CGameReferenceData(), wWorldID);
                        if (!pWorldRef)
                        {
                            BSAssertFail();
                            return;
                        }
                        GAMEWORLD_CREATE_REQUEST request;
                        request.wWorldID = wWorldID;
                        request.wLayer = 1;
                        request.Param.m_dw0 = pPC->GetJID();
                        request.Param.m_b4 = pWorldRef[0x26];
                        request.Param.m_dw8 = 0;
                        request.Param.m_b12 = pWorldRef[0x27];
                        request.Param.m_b13 = pWorldRef[0x28];
                        request.Param.m_dwDuration = *(const DWORD*)(pWorldRef + 0x2C);
                        request.Param.m_dwEmptyRemainTime = *(const DWORD*)(pWorldRef + 0x30);
                        request.Param.m_b24 = 0;
                        BYTE* pParty = (BYTE*)pPC->m_pParty;
                        if (pParty && pWorldRef[0x26] == 6)
                        {
                            PartyMemberList& lstMember = *(PartyMemberList*)(pParty + 0x14);
                            for (PartyMemberList::iterator it = lstMember.begin();
                                 it != lstMember.end(); ++it)
                            {
                                BYTE* pMember = *it;
                                if (pMember)
                                    request.Param.m_vecParam.push_back(
                                        *(const DWORD*)(pMember + 4));
                            }
                        }
                        else
                        {
                            request.Param.m_vecParam.push_back(pPC->GetJID());
                        }
                        // BUG(GS-734): a refused instance world is answered with the error 1.
                        if (GameWorldMgr_CreateInstanceWorld(pPC, GetSingleton_CGameWorldMgr(),
                                                             (const DWORD*)&request,
                                                             &request.Param) != 1)
                            SendTeleportError(pPC, pMsg, wResult);
                        return;
                    }
                }
            }

            if (!pPC->MoveTo(&dwKey, (WORD)dwRegion, vPos[0], vPos[1], vPos[2],
                             MOVE_MODE_TELEPORT))
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_FAILED);
                return;
            }
            SendTeleportDone(pPC, byKind, dwTargetID);
            return;
        }

    case TELEPORT_KIND_RETURN:
        {
            if (pPC->HasAvailableInteraction(0x1E) == 1)
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_FAILED);
                return;
            }
            if (pPC->QB_IsBlocked(QB_BLOCK_TELEPORT))
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_BLOCKED);
                return;
            }
            if (pPC->IHaveCart() == 1)
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_HAS_CART);
                return;
            }
            if (pPC->GetMaxLevel() > TELEPORT_FREE_LEVEL)
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_LEVEL);
                return;
            }
            BYTE byPoint = pMsg->ReadForwardOnly<BYTE>();
            if (byPoint != 2 && byPoint != 3)
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_INVALID);
                return;
            }
            float vPos[3] = { 0.0f, 0.0f, 0.0f };
            DWORD dwWorld = 0;
            DWORD dwRegion = 0;
            BOOL bFound = (byPoint == 2)
                ? GObjChar_GetReturnPointA(pPC, (WORD*)&dwRegion, vPos, (WORD*)&dwWorld)
                : GObjChar_GetReturnPointB(pPC, (WORD*)&dwRegion, vPos, (WORD*)&dwWorld);
            if (!bFound)
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_INVALID);
                return;
            }
            if ((WORD)dwRegion == 0)
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_NO_RETURN_POINT);
                return;
            }
            DWORD dwKey = GameWorld_MakeKey((WORD)dwWorld, 1);
            if (!pPC->MoveTo(&dwKey, (WORD)dwRegion, vPos[0], vPos[1], vPos[2],
                             MOVE_MODE_TELEPORT))
            {
                SendTeleportError(pPC, pMsg, TELEPORT_ERROR_INVALID);
                return;
            }
            SendTeleportDone(pPC, byKind, dwTargetID);
            return;
        }

    default:
        SendTeleportError(pPC, pMsg, TELEPORT_ERROR_UNKNOWN_KIND);
        return;
    }
}
