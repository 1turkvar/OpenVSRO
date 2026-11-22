#pragma once

#include <winsock2.h>
#include <windows.h>

// WorldContextController.h: CWorldContextController (vftable 0xB01258, 14 slots), the base of
// the world context controllers (CBattleArena-, CDataDriven-, CDefault-, CFlag-, CInstance-,
// CSiegeWorldContextController). Slot 1 is the shared "return 0" (0x559C70), slot 2 the shared
// "return 1" (0x677A00), slots 3 .. 13 are pure; the callers reach them through the
// WorldContextController_SlotN helpers (GObjChar.h, FleaMarket.h) until the class is ported
// with a later chunk, which adds the slots here in vtable order.

class CWorldContextController
{
public:
    // sub_6049B0 (controller in eax; the constructors of the derived controllers): the
    // vftable only.
    CWorldContextController() {}
    // scalar deleting destructor 0x6049C0
    virtual ~CWorldContextController() {}                                   // 0
};
