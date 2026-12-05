#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LWString
#include "SGuildEmblemView.h"
#include "CGFontTexture.h"    // the guild label

// SGuildView: the guild record the guild manager shares between its users (CICUser::m_pGuild +0x7C4, inlined
// getter 0x9DB0F0; acquired by CGuildManager::AcquireGuild 0x9A4F40, released by ReleaseGuild 0x9A4650).
// Reference counted; created with operator new (0x3C bytes), name ours (no RTTI). The emblems are the
// downloaded .crb pictures of the guild ("G<shard>_<guild id>_<revision>.crb") and of its union
// ("A<shard>_<union id>_<revision>.crb"), requested by CGuildManager::UpdateGuildEmblems.
struct SGuildView
{
    DWORD             dwRefCount;                // +0x00 users of the record (1 after AcquireGuild created it)
    LWString          strName;                   // +0x04 the guild name (the key in the manager's hash)
    CGFontTexture*    pNameLabel;                // +0x20 the "[guild name]" label (CICUser::OnTransformChanged)
    DWORD             dwGuildCrestRevision;      // +0x24 revision of pGuildEmblem's picture (-1 at first, 0 none)
    DWORD             dwUnionCrestRevision;      // +0x28 revision of pUnionEmblem's picture (-1 at first, 0 none)
    DWORD             dwUnionId;                 // +0x2C the union (alliance) id of the last UpdateGuildEmblems
    DWORD             dwGuildId;                 // +0x30
    // The two emblems (NULL: none); CICUser draws them 20 / 36 px left of the label.
    SGuildEmblemView* pGuildEmblem;              // +0x34
    SGuildEmblemView* pUnionEmblem;              // +0x38
};
C_ASSERT(sizeof(SGuildView) == 0x3C);
C_ASSERT(offsetof(SGuildView, dwRefCount)           == 0x00);
C_ASSERT(offsetof(SGuildView, strName)              == 0x04);
C_ASSERT(offsetof(SGuildView, pNameLabel)           == 0x20);
C_ASSERT(offsetof(SGuildView, dwGuildCrestRevision) == 0x24);
C_ASSERT(offsetof(SGuildView, dwUnionCrestRevision) == 0x28);
C_ASSERT(offsetof(SGuildView, dwUnionId)            == 0x2C);
C_ASSERT(offsetof(SGuildView, dwGuildId)            == 0x30);
C_ASSERT(offsetof(SGuildView, pGuildEmblem)         == 0x34);
C_ASSERT(offsetof(SGuildView, pUnionEmblem)         == 0x38);
