#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString

// BoneData (sizeof 0x9C): one bone/dummy record of a skeleton primitive (CPrimBranch), pooled through
// CMemPool<BoneData> (@0x1113AC0). Built by CPrimBranch::AllocBoneRecord / InitBoneRecord, filled by
// ReadBoneRecord, and pointed to by each CPrimNode (m_pBoneData). Promoted from the file-local
// CPrimBranchNode in CPrimBranch.cpp so CPrimNode can reference it by type (that TU keeps the historical
// spelling via a typedef). The child map is kept as its raw 12-byte std::map control block
// (proxy / head / size) -- the shape the PrimSkeleton obj helpers read; only touched fields are named.
struct BoneData
{
    BYTE    flag;            // +0x00  0 -> child format 1 (bone), 1 -> child format 2 (dummy)
    BYTE    _pad01[3];
    LString name1;           // +0x04  bone name (returned by CPrimNode::GetName)
    LString name2;           // +0x20  parent name (hierarchy link)
    float   transform0[7];   // +0x3C  identity quaternion(4) + translation(3)
    float   transform1[7];   // +0x58
    float   transform2[7];   // +0x74
    void*   childMapProxy;   // +0x90  std::map<name, child> control block (head sub_737400)
    void**  childMapHead;    // +0x94
    int     childMapSize;    // +0x98
};

C_ASSERT(offsetof(BoneData, name1)         == 0x04);
C_ASSERT(offsetof(BoneData, name2)         == 0x20);
C_ASSERT(offsetof(BoneData, transform0)    == 0x3C);
C_ASSERT(offsetof(BoneData, childMapProxy) == 0x90);
C_ASSERT(sizeof(BoneData) == 0x9C);
