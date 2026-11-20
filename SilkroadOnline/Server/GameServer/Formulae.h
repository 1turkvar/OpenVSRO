#pragma once

#include <windows.h>

#include "GameServer/GameSingleton.h"

class CFormulae;

// 0xD6A8E4
extern CFormulae* g_pFormulae;

// The combat formulas of the game server (the static object 0xCC3F8C, only a vtable). The
// formulas themselves (0x40da20 .. 0x410bb0: damage, the attack point ranges and their factors)
// are ported with the rest of the class in the next part.
class CFormulae : public CGameSingletonT<CFormulae, &g_pFormulae>
{
public:
    // Dynamic initializer 0x40da70 / sub_40DB00 (vf00 0x40dae0)
    CFormulae() {}
    virtual ~CFormulae() {}                                                 // 0
};

C_ASSERT(sizeof(CFormulae) == 4);

inline CFormulae* GetSingleton_CFormulae()
{
    return GameSingleton_Get(g_pFormulae);
}
