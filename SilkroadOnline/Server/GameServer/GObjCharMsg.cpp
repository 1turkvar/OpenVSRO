// GObjCharMsg.cpp: the message slots of CGObjChar (376 .. 385; 0x4B0D70 .. 0x4B22A2), the
// scheduler callbacks the constructor registers (0x4AC6B0 .. 0x4AC710) and the hwan bonus lookup
// of the reference data. The class is declared in GObjChar.h (GS25).

#include <winsock2.h>
#include <windows.h>
#include <math.h>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/GCharAutoCommandActor.h"
#include "GameServer/GObjChar.h"            // Provided by GS25 (branch wt/gs25)
#include "GameServer/GObjMobile.h"          // Provided by GS20b (branch wt/gs20b)
#include "GameServer/FleaMarket.h"
#include "GameServer/GameMath.h"
#include "GameServer/GameNet.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"

// The message handlers of a character, indexed by the low 11 bits of the opcode (0xCCF110, 8-byte
// member pointers; zero in the image, filled at run time by code outside the dumps).
typedef int (CGObjChar::*PFN_CHAR_MSG_HANDLER)(CMsg* pMsg);
PFN_CHAR_MSG_HANDLER g_apfnCharMsgHandler[0x800];
// The index of the last message slot 376 dispatched (word_D6DE14).
WORD g_wLastCharMsgIndex;

C_ASSERT(sizeof(PFN_CHAR_MSG_HANDLER) == 8);

// ---------------------------------------------------------------------------------------------
// Provided by the skill part (GS62): sub_59B7C0 (message in edi, block in ebx): the skill request.
void SkillBlock_OnRequest(void* pBlock, CMsg* pMsg);
// Provided by GS63: sub_5A16C0 (__stdcall; CGObjChar::vf377 after a move starts with (1, 0)).
void __stdcall SkillBlock_5A16C0(void* pBlock, int nArg, int nZero);
// Provided by the suspect user manager (GS43): sub_527C80 (manager in eax, JID pushed): the JID
// is already logged; sub_527D40 (manager in eax; JID, message pushed): logs the packet.
BYTE SuspectUserManager_IsLogged(CSuspectUserManager* pMgr, DWORD dwJID);
void SuspectUserManager_LogPacket(CSuspectUserManager* pMgr, DWORD dwJID, CMsg* pMsg);

namespace
{

// (WORD)angle / 65535 * 360 degrees in radians (0xB45C28, 0xB45C30, (float)pi / 180 0xB45E00).
inline float WordToAngle(WORD wAngle)
{
    return (float)((double)wAngle / 65535.0 * 360.0 * (double)0.017453292f);
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The scheduler callbacks (vcall thunks of the slots, registered by the constructor)

// sub_4AC6B0
void CGObjChar::OnSchedule1s()
{
    vf364();
}

// sub_4AC6C0
void CGObjChar::OnSchedule30s()
{
    vf368();
}

// sub_4AC6D0
void CGObjChar::OnSchedule10s()
{
    vf365();
}

// sub_4AC6F0
void CGObjChar::OnSchedule4s()
{
    vf362();
}

// sub_4AC700
void CGObjChar::OnSchedule60s()
{
    vf366();
}

// sub_4AC710
void CGObjChar::OnSchedule600s()
{
    vf367();
}

// ---------------------------------------------------------------------------------------------
// sub_4AC7D0 (reference data in edx, level pushed; CGObjChar::vf198): the bonuses of a hwan level
// (the vector +0x8CC); a level beyond it asserts and gives NULL.

const std::vector<GOBJ_HWAN_BONUS>* GameReferenceData_GetHwanBonus(CGameReferenceData* pRef,
                                                                   BYTE byLevel)
{
    const std::vector<const std::vector<GOBJ_HWAN_BONUS>*>& vec =
        *(const std::vector<const std::vector<GOBJ_HWAN_BONUS>*>*)((BYTE*)pRef + 0x8CC);
    if (byLevel >= vec.size())
    {
        BSAssertFail();
        return NULL;
    }
    return vec[byLevel];
}

// ---------------------------------------------------------------------------------------------
// Slot 376 and the unknown messages

// CGObjChar::vf376 (0x4B0D70): the handler of the opcode; opcodes with bit 0x800 are unknown.
int CGObjChar::vf376(CMsg* pMsg)
{
    WORD wOpcode = pMsg->GetOpcode();
    WORD wIndex = wOpcode & 0x7FF;
    g_wLastCharMsgIndex = wIndex;
    if ((wOpcode & 0xFFF) != wIndex)
        return OnUnhandledMsg(pMsg);
    return (this->*g_apfnCharMsgHandler[wIndex])(pMsg);
}

// sub_4B0DD0 (__thiscall): logged and dropped; the character dies (3) and a player is cut off
// (with its exchange cancelled).
int CGObjChar::OnUnhandledMsg(CMsg* pMsg)
{
    LogPrintf(0, "Unhandled Game SR_MSG: 0x%x [data size: %d]", pMsg->GetOpcode(),
              pMsg->GetPayloadSize() & 0x7FFF);
    pMsg->SkipRemaining();
    SetLifeState(3, 0xFF, 0.0f);
    if (IsPC() == 1)
    {
        void* pExchange = GObjPC_GetExchange(this);
        if (pExchange)
        {
            GObjPCExchange_Cancel(pExchange);
            LogPrintf(0x2000001, "It has been detected to abuse trade (char_name: %s)",
                      GetCharName());
        }
        LogPrintf(0x2000001,
                  "unknown packet sender detected!!! will be disconnected (char_name: %s)",
                  GetCharName());
        GObjPC_Disconnect((CGObjPC*)this, 4);
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// The move messages

// CGObjChar::vf377 (0x4B0EA0): 0x7021, the move request; the move is answered with 0xB021 to the
// region.
int CGObjChar::vf377(CMsg* pMsg)
{
    if (!m_pRegionLink)
        BSAssertFail();
    if (IsPC())
    {
        if (*(const DWORD*)((const BYTE*)this + 0xC44))
            return 0;
        BYTE byState = m_pLifeState[6];
        if (vf336() || (byState != 0 && byState != 1))
        {
            pMsg->SkipRemaining();
            return 0;
        }
    }

    GOBJ_MOVE_INFO move;
    move.x = 0;
    move.y = 0;
    move.z = 0;
    MoveInfo_Read(&move, pMsg, FALSE);
    if (move.byType != GOBJ_MOVE_BY_CMD && move.byType != GOBJ_MOVE_BY_DEST)
    {
        pMsg->SkipRemaining();
        return 0;
    }
    if (GetMotionState() == 8 || GetMotionState() == 0x10 || GetMotionState() == 0x12)
        return 0;
    if (vf360())
        return 0;
    DWORD dwAbnormal = *(const DWORD*)((const BYTE*)this + 0xD34);
    if ((dwAbnormal & 0xC1) || (dwAbnormal & 0x4000))
        return 0;
    if (!StartMove(&move))
        return 0;
    if (IsPC() == 1)
        GObjChar_4E0C60(this, 0);
    SkillBlock_5A16C0(&m_SkillBlock, 1, 0);

    CMsg* pAnswer = GameMsg_Alloc(0xB021);
    pAnswer->WriteBytes(&m_dwGameID, 4);
    MoveInfo_Write(&m_Move, pAnswer, FALSE);
    BYTE bySource = 1;
    if (m_Move.byType != GOBJ_MOVE_BY_CMD)
    {
        // BUG(GS-514): the destination coordinates themselves are normalized and compared with
        // the direction, not the offset to them.
        float afDest[3];
        afDest[0] = (float)m_Move.x;
        afDest[1] = (float)m_Move.y;
        afDest[2] = (float)m_Move.z;
        float afDir[3];
        afDir[0] = m_vDir[0];
        afDir[1] = m_vDir[1];
        afDir[2] = m_vDir[2];
        Vec3_Normalize(afDest);
        float fDot = afDir[1] * afDest[1] + afDir[0] * afDest[0] + afDir[2] * afDest[2];
        if (!(acos(fDot) > (double)0.78539819f))
            bySource = 0;
    }
    pAnswer->WriteBytes(&bySource, 1);
    if (bySource)
    {
        // The source position (x10; WORDs in a field region).
        const GOBJ_PLACE& place = GObj_Place(this);
        pAnswer->WriteBytes(&place.wRegionID, 2);
        if (place.wRegionID & 0x8000)
        {
            int nZ = (int)(place.z * 10.0);
            int nX = (int)(place.x * 10.0);
            pAnswer->WriteBytes(&nX, 4);
            pAnswer->WriteBytes(&place.y, 4);
            pAnswer->WriteBytes(&nZ, 4);
        }
        else
        {
            DWORD dwZ = (WORD)(int)(place.z * 10.0);
            DWORD dwX = (WORD)(int)(place.x * 10.0);
            pAnswer->WriteBytes(&dwX, 2);
            pAnswer->WriteBytes(&place.y, 4);
            pAnswer->WriteBytes(&dwZ, 2);
        }
    }
    GObj_SendToRegion(this, pAnswer);
    SaveLastPlace();
    SetMotionState((BYTE)((m_Move.bySpeedMode != 0) + 2), 0xFF, 0.0f);
    if (m_pCmdSource && !IsPC())
        m_pCmdSource->Slot07(6, NULL, 0);
    return 0;
}

// CGObjChar::vf378 (0x4B1210): a place (sub_4B22B0 / sub_4B2320: CMsg::Read<GOBJ_PLACE>) to move
// to with reason 7.
int CGObjChar::vf378(CMsg* pMsg)
{
    GOBJ_PLACE place;
    place.dw00 = 0;
    place.dw04 = 0;
    place.wRegionID = 0;
    place.x = 0.0f;
    place.y = 0.0f;
    place.z = 0.0f;
    pMsg->Read(place);
    MoveToPlace(place, 7);
    return 0;
}

// CGObjChar::vf379 (0x4B12A0): the stop request (angle WORD).
int CGObjChar::vf379(CMsg* pMsg)
{
    if (!m_pRegionLink)
        BSAssertFail();
    if ((IsPC() && vf336()) || m_Move.byType == GOBJ_MOVE_BY_DEST)
    {
        pMsg->SkipRemaining();
        return 0;
    }
    WORD wAngle = pMsg->ReadForwardOnly<WORD>();
    StopMove(WordToAngle(wAngle), 1);
    pMsg->SkipRemaining();
    return 0;
}

// CGObjChar::vf380 (0x4B1360): the turn request (angle WORD), answered with 0xB024 to the region.
int CGObjChar::vf380(CMsg* pMsg)
{
    if (!m_pRegionLink)
        BSAssertFail();
    if (IsPC() && vf336())
        return 0;
    if (m_Move.byType == GOBJ_MOVE_BY_DEST && IsMoving())
    {
        pMsg->SkipRemaining();
        return 0;
    }
    WORD wAngle = pMsg->ReadForwardOnly<WORD>();
    DWORD dwAngle = wAngle;
    StopTurn(WordToAngle(wAngle));
    CMsg* pAnswer = GameMsg_Alloc(0xB024);
    pAnswer->WriteBytes(&m_dwGameID, 4);
    pAnswer->WriteBytes(&dwAngle, 2);
    GObj_SendToRegion(this, pAnswer);
    return 0;
}

// ---------------------------------------------------------------------------------------------
// The motion messages

// CGObjChar::vf381 (0x4B1450): the motion request (BYTE).
int CGObjChar::vf381(CMsg* pMsg)
{
    BYTE byMotion = pMsg->ReadForwardOnly<BYTE>();
    ChangeMotion(byMotion);
    return 0;
}

// sub_4B1480 (character in eax): 2 / 3 walk / run, 4 sit (players) toggles with 0, 12; the change
// is sent with SendStateChange(1).
void CGObjChar::ChangeMotion(BYTE byMotion)
{
    if (vf360())
        return;
    // The object +0x1F0 of the skill block (+0xC20): its +0x18 -> +8 -> +0x4A4 data 1 blocks.
    BYTE* pObj = *(BYTE**)((BYTE*)&m_SkillBlock + 0x1F0);
    if (pObj)
    {
        BYTE* pData = *(BYTE**)(pObj + 0x18);
        if (pData && **(DWORD**)(*(BYTE**)(pData + 8) + 0x4A4) == 1)
            return;
    }
    BYTE byCur = GetMotionState();
    if (byCur == 0x12)
        return;
    if (byMotion == 4 && (!IsPC() || m_pLifeState[0x0E] == 1))
        return;
    m_AutoCommandActor.OnMotionChange(byMotion);
    if (byMotion == 4 && (byCur == 2 || byCur == 3))
        StopMove(GetMoveAngle(), 1);

    byCur = GetMotionState();
    if (byMotion == 4 && byCur == byMotion)
        byMotion = 0;
    else if (byMotion == 4 && byCur == 0)
        byMotion = 4;
    else if (byCur == byMotion)
        return;

    switch (byMotion)
    {
    case 2:
    case 3:
        if (byCur != 0 && byCur != 2 && byCur != 3)
            return;
        SetSpeedMode(byMotion != 2);
        break;
    case 0:
        if (byCur != 4)
            return;
        SetMotionState(0x12, 0, 1.5f);
        break;
    case 4:
        if (byCur)
            return;
        SetMotionState(0x12, 4, 1.5f);
        break;
    case 12:
        SetMotionState(0x0C, 0xFF, 0.0f);
        break;
    default:
        BSAssertFail();
        return;
    }
    SendStateChange(1, byMotion);
}

// CGObjChar::vf383 (0x4B21B0): the skill request (0x7074 of the skill block).
int CGObjChar::vf383(CMsg* pMsg)
{
    SkillBlock_OnRequest(&m_SkillBlock, pMsg);
    if (IsPC() == 1)
        GObjChar_4E0C60(this, 0);
    return 0;
}

// CGObjChar::vf384 (0x4B1630): the emotion (BYTE), sent as 0x3091 to the region.
int CGObjChar::vf384(CMsg* pMsg)
{
    BYTE byEmotion;
    pMsg->Read(byEmotion);
    CMsg* pAnswer = GameMsg_Alloc(0x3091);
    pAnswer->WriteBytes(&m_dwGameID, 4);
    pAnswer->WriteBytes(&byEmotion, 1);
    GObj_SendToRegion(this, pAnswer);
    return 0;
}

// CGObjChar::vf385 (0x4B21E0): the automatic command request (0x7074). A player whose message
// still holds data after it is logged once (suspect users) and cut off.
int CGObjChar::vf385(CMsg* pMsg)
{
    m_AutoCommandActor.OnRequest(pMsg, FALSE);
    if (IsPC() && pMsg->m_lRefCount == 1 && pMsg->GetUnreadSize())
    {
        DWORD dwJID = GetJID();
        if (!g_pSuspectUserManager)
            BSAssertFail();
        if (!SuspectUserManager_IsLogged(g_pSuspectUserManager, dwJID))
            SuspectUserManager_LogPacket(GetSingleton_CSuspectUserManager(), dwJID, pMsg);
        GObjPC_Disconnect((CGObjPC*)this, 4);
    }
    pMsg->SkipRemaining();
    return 0;
}
