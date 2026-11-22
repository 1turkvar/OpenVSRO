#pragma once

#include "SR_GameServer/Quest/NormalEvent.h"

// QEV_CHINS_COURAGE_BOX.h: the event QEV_CHINS_COURAGE_BOX, a CNormalEvent with a vftable of its
// own. Its own slots come with later chunks.

class CQEV_CHINS_COURAGE_BOX : public CNormalEvent
{
public:
    explicit CQEV_CHINS_COURAGE_BOX(const char* pszCodeName)
        : CNormalEvent(pszCodeName)
    {
    }
};

// The global object (0xD65170; dynamic initializer sub_913610, exit function sub_9135C0 runs
// CNormalEvent::dtor).
extern CQEV_CHINS_COURAGE_BOX g_QEV_CHINS_COURAGE_BOX;
