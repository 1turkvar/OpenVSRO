#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LWString
#include "SGuildEmblemView.h"
#include "CGFontTexture.h"    // the guild label

// SGuildView: the guild record a CICUser shares through the guild manager (CICUser::m_pGuild +0x7C4,
// inlined getter 0x9DB0F0; acquired by CGuildManager::AcquireGuild 0x9A4F40, released by
// ReleaseGuild 0x9A4650; unported). Typed view; no sizeof claim.
struct SGuildView
{
    DWORD             dwUnknown00;    // +0x00
    LWString          strName;        // +0x04
    CGFontTexture*    pNameLabel;     // +0x20 the "[guild * grant]" label (CICUser::OnTransformChanged)
    BYTE              reserved_24[0x0C];
    DWORD             dwGuildId;      // +0x30
    // The two emblems (NULL: none). Assumed guild / union in the argument order of UpdateGuildEmblems
    // (guild crest revision before the union's); CICUser draws them 20 / 36 px left of the label.
    SGuildEmblemView* pGuildEmblem;   // +0x34
    SGuildEmblemView* pUnionEmblem;   // +0x38
};
C_ASSERT(offsetof(SGuildView, strName)      == 0x04);
C_ASSERT(offsetof(SGuildView, pNameLabel)   == 0x20);
C_ASSERT(offsetof(SGuildView, dwGuildId)    == 0x30);
C_ASSERT(offsetof(SGuildView, pGuildEmblem) == 0x34);
C_ASSERT(offsetof(SGuildView, pUnionEmblem) == 0x38);
