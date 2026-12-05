// NetProcessInNavAndSkill.cpp (D:\vss-od\Silkroad\Client\client\NetProcessInNavAndSkill.cpp): the CNetProcessIn
// handlers of the movement, the speeds and the skill actions.
#include "CNetProcessIn.h"
#include "MsgStreamBuffer.h"
#include "CIGIDObject.h"
#include "CICharactor.h"
#include "CICUser.h"
#include "CICPlayer.h"                  // g_pLocalPlayer: the COS data
#include "CICCos.h"                     // g_CICCosRuntimeClass
#include "CICMonster.h"                 // g_CICMonsterRuntimeClass
#include "CCOSDataMgr.h"
#include "SMovementCtl.h"               // g_pLocalMovementOwner
#include "CGInterface.h"                // g_pCGInterface: the system messages

// --- unported callees ---
// 0xA56680 (free, index HandleSkillActionPacket): a skill action state change (type, action id).
extern void (__stdcall* HandleSkillActionPacket)(CMsgStreamBuffer* pMsg);                       // 0xA56680
// 0x9E11E0 (SMovementCtl, index ReconcilePosition): move the server position to *pPos of region *pwRegion.
extern void (__thiscall* SMovementCtl_ReconcilePosition)(SMovementCtl* pMovement, const WORD* pwRegion,
                                                          const D3DXVECTOR3* pPos, int nFlags);   // 0x9E11E0

// 0x0110A7D0: a skill action message arrived (set by OnSkillAction; read by the skill deco code).
BYTE g_bSkillActionReceived = 0;

namespace
{
    const char  kSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NetProcessInNavAndSkill.cpp";

    const double kAngleUnits       = 65535.0;               // the 16-bit heading of the messages
    const double kDegreesPerCircle = 360.0;
    const double kDegreesToRadians = 0.01745329238474369;
    const DWORD  kCosMoveDelayMs   = 3000;                  // SCOSInfo::dwField163D0 after a move
    const BYTE   LIFE_STATE_DEAD   = 2;                     // SICharInfo::lifeState

    // The message heading (0 .. 65535 for a full turn) in radians, as the objects keep it.
    float HeadingFromMessage(WORD wAngle)
    {
        const float fRadians = (float)((double)wAngle / kAngleUnits * kDegreesPerCircle * kDegreesToRadians);
        return CIGIDObject::NormalizeAnglePlusHalfPi(fRadians);
    }

    // The 14-byte position block of the movement messages.
    #pragma pack(push, 1)
    struct SMsgPosition
    {
        D3DXVECTOR3 vPos;       // +0x00
        WORD        wAngle;     // +0x0C
    };
    #pragma pack(pop)
    C_ASSERT(sizeof(SMsgPosition) == 0x0E);

}

// 0x8A4960 [0xB071]
void CNetProcessIn::OnSkillAction(CMsgStreamBuffer* pMsg)
{
    g_bSkillActionReceived = 1;
    HandleSkillActionPacket(pMsg);
}

// 0x8A4EC0 [0xB024]
void CNetProcessIn::OnObjectTurn(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    WORD  wAngle = 0;
    *pMsg >> dwGID;
    *pMsg >> wAngle;
    if ( dwGID == g_pLocalMovementOwner->m_dwGID )
        return;
    const float fHeading = HeadingFromMessage(wAngle);
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 836));
    CICharactor* pDisplay = pCharactor->GetDisplayCharacter();
    if ( !pDisplay->m_movement.bCorrecting )
        pDisplay->m_movement.TurnTowards(fHeading, 0);
    pDisplay->m_movement.SetTargetHeading(fHeading);
}

// 0x8A4F80 [0xB023]
void CNetProcessIn::OnObjectStop(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    WORD  wRegionId = 0;
    SMsgPosition position;
    *pMsg >> dwGID;
    *pMsg >> wRegionId;
    pMsg->ReadBytes(&position, sizeof(position));
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 855));
    if ( pCharactor->m_bMovementFrozen )
        return;
    CICharactor* pDisplay = pCharactor->GetDisplayCharacter();
    if ( pDisplay->IsKindOf(&g_CICCosRuntimeClass) )
    {
        // An own COS whose move delay ran out waits 3 s again.
        SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwGID);
        if ( pCos && pCos->dwField163CC && (int)pCos->dwField163D0 < 0 )
            pCos->dwField163D0 = kCosMoveDelayMs;
    }
    if ( (pDisplay->IsKindOf(&g_CICMonsterRuntimeClass) || pDisplay->IsKindOf(&g_CICCosRuntimeClass))
         && pDisplay->lifeState == LIFE_STATE_DEAD )
        return;
    SMovementCtl* pMovement = &pDisplay->GetDisplayCharacter()->m_movement;
    const float fHeading = HeadingFromMessage(position.wAngle);
    pMovement->ResetMovement(wRegionId, 0, fHeading);     // the first two arguments are not read
    SMovementCtl_ReconcilePosition(pMovement, &wRegionId, &position.vPos, 0);
}

// 0x8A51E0 [0xB04F]
void CNetProcessIn::OnResultError14(CMsgStreamBuffer* pMsg)
{
    ShowResultError(pMsg, 14);
}

// 0x8A5230 [0xB402]
void CNetProcessIn::OnUserNameFlags(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byFlags = 0;
    *pMsg >> dwGID;
    *pMsg >> byFlags;
    CICUser* pUser = static_cast<CICUser*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 957));
    pUser->ApplyHostileAndNameFlags(byFlags);
}

// 0x8A5280 [0x30D0]
void CNetProcessIn::OnObjectSpeed(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    float fWalkSpeed = 0.0f;
    float fRunSpeed = 0.0f;
    *pMsg >> dwGID;
    *pMsg >> fWalkSpeed;
    *pMsg >> fRunSpeed;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 969));
    SMovementCtl& movement = pCharactor->GetDisplayCharacter()->m_movement;
    movement.SetSpeed(0, fWalkSpeed, 0.0f, 0.0f);
    movement.SetSpeed(1, fRunSpeed, 0.0f, 0.0f);
}

// 0x8A52F0 [0x3200]
void CNetProcessIn::OnObjectHwanSpeed(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    float fHwanSpeed = 0.0f;
    *pMsg >> dwGID;
    *pMsg >> fHwanSpeed;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 983));
    const float fRatio = 100.0f / fHwanSpeed;
    pCharactor->GetDisplayCharacter()->m_fHwanSpeedRatio = fRatio;
}
