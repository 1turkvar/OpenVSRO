#pragma once

#include <winsock2.h>
#include <windows.h>

// The world key the manager keeps at +4 (WORD world ID, WORD layer).
struct ROC_WORLD_KEY
{
    WORD    wWorldID;       // +0
    WORD    wLayer;         // +2
};
