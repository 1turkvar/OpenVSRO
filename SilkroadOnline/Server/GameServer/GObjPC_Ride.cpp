#include "GameServer/GObjPC.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "GameServer/FleaMarket.h"
#include "GameServer/GameNet.h"
#include "GameServer/GObjCOS.h"
#include "GameServer/GSkillObject.h"
#include "GameServer/GObjPC_Calls.h"

// GObjPC_Ride.cpp: riding a COS and the COS slots of CGObjPC (0x4EC640 .. 0x4EC8B0, 0x4EF300 ..
// 0x4EF380, 0x4EF880, 0x4F1230). The COS manager is m_COSManager (+0x1CE8); the ridden object
// is its +0x30 (player +0x1D18, GObjPC_GetRide).

namespace
{

// 0xB0CB: the ride state of the player (BYTE 1, the player, BYTE riding, the COS) to the region.
void PC_SendRideState(CGObjPC* pPC, BYTE byRiding, CGObjChar* pRide)
{
    CMsg* pMsg = GameMsg_Alloc(0xB0CB);
    BYTE byOne = 1;
    DWORD dwRideID = pRide->m_dwGameID;
    pMsg->WriteBytes(&byOne, 1);
    pMsg->WriteBytes(&pPC->m_dwGameID, 4);
    pMsg->WriteBytes(&byRiding, 1);
    pMsg->WriteBytes(&dwRideID, 4);
    GObj_SendToRegion(pPC, pMsg);
}

// The buff of the skill block +0x1F0 (player +0xC20) whose skill has 1 as its first parameter
// (the transform buff): it ends before the player mounts.
inline void* PC_GetTransformBuff(CGObjPC* pPC)
{
    return *(void**)((BYTE*)&pPC->m_SkillBlock + 0x1F0);
}

} // namespace

// sub_4EC640 (result in ecx, player pushed; sub_4FA430, sub_4FB2C0, sub_5119B0): the player
// mounts the COS of the manager (sub_4FC4D0): the transform buff ends, slot 426, the state
// byte +0x0E becomes 1, the speed and the COS follow, 0xB0CB to the region. 0 when the manager
// refuses or (asserted, result 2) there is no ridden object.
BOOL GObjPC_MountCOS(WORD* pwResult, CGObjPC* pPC)
{
    if (!COSManager_PrepareMount(&pPC->m_COSManager, pwResult))
        return FALSE;
    CGObjChar* pRide = GObjPC_GetRide(pPC);
    if (!pRide)
    {
        BSAssertFail();
        *pwResult = 2;
        return FALSE;
    }
    BYTE* pBuff = (BYTE*)PC_GetTransformBuff(pPC);
    if (pBuff)
    {
        BYTE* pActive = *(BYTE**)(pBuff + 0x18);
        if (pActive && **(DWORD**)(*(BYTE**)(pActive + 8) + 0x4A4) == 1)
            Buff_End(pBuff, 0);
    }
    pPC->vf426();
    pPC->m_pLifeState[0x0E] = 1;
    pPC->UpdateSpeed();
    static_cast<CGObjCOS*>(pRide)->FollowOwnerSpeedMode();
    *pwResult = 1;
    PC_SendRideState(pPC, 1, pRide);
    return TRUE;
}

// sub_4EC750 (result in eax, player in ecx; sub_4FBDD0, sub_5119B0): the player gets off (result
// 3 without a ridden object, 0 when sub_4FC6D0 refuses); a vehicle COS is also taken off the
// manager (sub_4FBE20). 0xB0CB to the region.
BOOL GObjPC_DismountCOS(WORD* pwResult, CGObjPC* pPC)
{
    CGObjChar* pRide = GObjPC_GetRide(pPC);
    if (!pRide)
    {
        *pwResult = 3;
        return FALSE;
    }
    if (!COSManager_Dismount(pwResult, &pPC->m_COSManager))
        return FALSE;
    if (pRide->IsVehicle() == 1)
        COSManager_Sub4FBE20(&pPC->m_COSManager, pRide->m_dwGameID, 0, 1, pwResult);
    PC_SendRideState(pPC, 0, pRide);
    return TRUE;
}

// 303 (0x4EC820): a riding player sets the speed mode of the COS.
void CGObjPC::SetSpeedMode(BYTE byMode)
{
    if (IsRiding())
        COSManager_SetSpeedMode(&m_COSManager, byMode);
    else
        CGObjChar::SetSpeedMode(byMode);
}

// sub_4EC860 (character in esi; sub_6182A0): the character has a cart (slot 187) and job state 1.
BOOL GObjChar_HasCartAndJobState1(CGObjChar* pChar)
{
    return pChar->IHaveCart() == 1 && pChar->GetJobState() == 1;
}

// 186 (0x4EC890)
int CGObjPC::IHaveTradeItem()
{
    return COSManager_HasTradeItem(&m_COSManager);
}

// 187 (0x4EC8A0)
int CGObjPC::IHaveCart()
{
    return COSManager_HasCart(&m_COSManager);
}

// 188 (0x4EC8B0)
int CGObjPC::GetWorldLayerEventHandlers2()
{
    return COSManager_Sub4FD6A0(&m_COSManager);
}

// 300 (0x4EF340): a riding player stops the COS too.
void CGObjPC::StopMove(float fAngle, int nArg2)
{
    CGObjChar::StopMove(fAngle, nArg2);
    if (IsRiding() == 1)
        COSManager_StopMove(&m_COSManager, &fAngle, &nArg2);
}

// 304 (0x4EF380): the ridden object moves while the player rides.
BOOL CGObjPC::IsMoving()
{
    if (IsRiding() == 1)
    {
        CGObjChar* pRide = GObjPC_GetRide(this);
        if (pRide)
            return pRide->IsMoving();
    }
    return CGObjMobile::IsMoving();
}

// 305 (0x4EF300): a riding player does not move by itself (1); otherwise slot 392 must allow
// the step.
int CGObjPC::MoveBy(const float* pStep)
{
    if (IsRiding() == 1)
        return 1;
    if (!vf392((DWORD)pStep))
        return 0;
    return CGObjMobile::MoveBy(pStep);
}

// 360 (0x4EF880): casting, or the first command of the auto command actor runs a skill chain.
BOOL CGObjPC::IsCasting()
{
    if (CGObjChar::IsCasting())
        return TRUE;
    return m_AutoCommandActor.IsChainRunning() ? TRUE : FALSE;
}

// 392 (0x4F1230): the COS manager checks the step (sub_4FD1D0); when it refuses, 0x30E7 with
// its error and the player stops at his angle. 1 when the step is allowed.
int CGObjPC::vf392(DWORD dwArg1)
{
    BYTE byError = 0;
    if (COSManager_CheckStep(&m_COSManager, (const float*)dwArg1, &byError))
        return 1;
    CMsg* pMsg = AllocMsgForPeer(0x30E7);
    pMsg->WriteBytes(&byError, 1);
    SendMsgToPeer(pMsg);
    StopMove(GetMoveAngle(), 1);
    return 0;
}
