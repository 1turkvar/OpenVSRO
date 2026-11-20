#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/BSDebug.h"

// CGame: the game world of the server (CMainProcess + 0x400D0, 0x22E0 bytes, g_pGame).
//
// Provided by GS3 (CGame::ctor 0x412610, CGame::dtor 0x412860, CGame::vf00): only the size is
// fixed here so that the main process can hold it; GS3 replaces the body with the class and
// its calls (GameServerExtern.h, block GS3).
class CGame
{
public:
    CGame();
    virtual ~CGame();                           // 0

    BYTE    m_abBody[0x22DC];                   // +004
};

C_ASSERT(sizeof(CGame) == 0x22E0);
