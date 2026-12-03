#include "SMovementCtl.h"

CICharactor* g_pLocalMovementOwner = NULL;   // 0x00EEF5F0

// 0x9E0CD0
SMovementCtl::SMovementCtl()
{
    // The three position blocks: cell, mesh object, region and position (not the heading of the
    // first two, exact).
    curPos.place.dw00 = 0;
    curPos.place.dw04 = 0;
    curPos.place.wRegionID = 0;
    curPos.place.x = 0.0f;
    curPos.place.y = 0.0f;
    curPos.place.z = 0.0f;
    startPos.place.dw00 = 0;
    startPos.place.dw04 = 0;
    startPos.place.wRegionID = 0;
    startPos.place.x = 0.0f;
    startPos.place.y = 0.0f;
    startPos.place.z = 0.0f;
    destPos.place.dw00 = 0;
    destPos.place.dw04 = 0;
    destPos.place.wRegionID = 0;
    destPos.place.x = 0.0f;
    destPos.place.y = 0.0f;
    destPos.place.z = 0.0f;
    destPos.fAngle = 0.0f;

    fSpeedScale   = 1.0f;
    pOwner        = NULL;
    fUnknown90    = 0.0f;
    bLocalControl = 0;
    byUnknown94   = 0;
    dwUnknownB0   = 0;
    fUnknown98    = 0.0f;
    fTargetHeading = 0.0f;
    fUnknown9C    = 0.0f;
    fUnknownA0    = 0.0f;
    bTurning      = 0;
}

// 0x9DFFD0
int SMovementCtl::Initialize(CICharactor* pNewOwner)
{
    pOwner          = pNewOwner;
    bRun            = 0;
    byMode          = 0;
    byTurnFlags     = 0;
    dwPendingAction = 0;
    bMoving         = 0;
    return 0;
}

// 0x9E0000
void SMovementCtl::SetActive(int bActive)
{
    bLocalControl = bActive;
    if (bActive)
        g_pLocalMovementOwner = pOwner;
}

// 0x9E00D0
int SMovementCtl::ClearMovementState()
{
    bMoving         = 0;
    dwPendingAction = 0;
    byMode          = 0;
    return 0;
}
