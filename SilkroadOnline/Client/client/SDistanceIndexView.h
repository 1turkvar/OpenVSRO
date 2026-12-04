#pragma once

#include <windows.h>    // DWORD, C_ASSERT
#include <stddef.h>     // offsetof
#include "SDistanceIndexNode.h"

// SDistanceIndexView: the two distance-sorted entity indexes CICPlayer::OnTimer rebuilds on its timer
// 13 (globals 0xEC24C0: by distance to the local character, 0xEC24E4: by distance to the
// camera). An AVL tree over a reusable node block list (insert 0x84A350, lib code in the index;
// unported); Reset is the inlined "forget every node, keep the blocks" step of OnTimer. The camera index
// is handed to the world in CGame's render phase 2 (IMAP slot 12, SWorld::SetCameraDistanceIndex): its
// characters are drawn back to front around the water (SWorld::DrawOutdoorWorld / DrawDungeonWorld).
struct SDistanceIndexView
{
    const void*         vfptr;          // +0x00
    DWORD               dwUnknown04;    // +0x04
    void*               pFirstBlock;    // +0x08 node blocks
    void*               pNextFree;      // +0x0C next node to hand out
    DWORD               nCapacity;      // +0x10 nodes of the first block (CGame::LoadGameData: 10000)
    int                 nCount;         // +0x14 nodes in use
    DWORD               dwUnknown18;    // +0x18
    SDistanceIndexNode* pRoot;          // +0x1C
    SDistanceIndexNode* pEnd;           // +0x20 the end of an iteration (NULL; SWorld's scene draws walk the camera index from the largest key down)

    void Reset()
    {
        pNextFree = pFirstBlock;
        nCount    = 0;
        pRoot     = NULL;
    }
};
C_ASSERT(offsetof(SDistanceIndexView, pFirstBlock) == 0x08);
C_ASSERT(offsetof(SDistanceIndexView, nCapacity)   == 0x10);
C_ASSERT(offsetof(SDistanceIndexView, nCount)      == 0x14);
C_ASSERT(offsetof(SDistanceIndexView, pRoot)       == 0x1C);
C_ASSERT(sizeof(SDistanceIndexView) == 0x24);
