#pragma once

#include <windows.h>    // BYTE, DWORD, C_ASSERT
#include <stddef.h>     // offsetof

// SDistanceIndexNode: a node of SDistanceIndexView (AVL tree; the node builder 0x849D60 allocates them
// from the index's own block list).
struct SDistanceIndexNode
{
    SDistanceIndexNode* pParent;    // +0x00
    SDistanceIndexNode* pLeft;      // +0x04
    SDistanceIndexNode* pRight;     // +0x08
    DWORD               dwHeight;   // +0x0C
    BYTE                byBalance;  // +0x10
    BYTE                abyPad11[3];
    DWORD               dwKey;      // +0x14 distance * 10
    DWORD               dwValue;    // +0x18 the entity id (CIEntity::m_dwEntityId)
};
C_ASSERT(offsetof(SDistanceIndexNode, dwKey)   == 0x14);
C_ASSERT(offsetof(SDistanceIndexNode, dwValue) == 0x18);
