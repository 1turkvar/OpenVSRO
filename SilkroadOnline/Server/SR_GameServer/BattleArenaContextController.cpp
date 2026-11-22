#include "SR_GameServer/WorldContextController.h"

#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"

// BattleArenaContextController.cpp: the folded slot bodies 0x604E00 .. 0x605140 of the world
// context controllers (CBattleArena-, CDataDrivenWCC_NormalizeA, CDefault-, CFlag-,
// CInstanceWorldContextController); CBattleArenaContextController itself comes with a later
// chunk. Each is __stdcall with the controller unused and only calls the object's slot.

// sub_604E00 (slot 3): slot 356 of the object.
int CWorldContextController::ForwardIsEnemy(CGObjChar* pChar, DWORD dwArg)
{
    return pChar->IsEnemyDefault(dwArg);
}

// sub_605100 (slot 4): slot 401.
int CWorldContextController::ForwardSlot04(CGObjChar* pChar, DWORD dwArg1, DWORD dwArg2)
{
    return static_cast<CGObjPC*>(pChar)->vf401(dwArg1, dwArg2);
}

// sub_604E20 (slot 5): slot 394.
int CWorldContextController::ForwardCheckAttackable(CGObjChar* pChar, int nArg1, int nArg2,
                                                    int nArg3)
{
    return pChar->CheckAttackableDefault(nArg1, nArg2, nArg3);
}

// sub_605120 (slot 6): sub_5297E0 (the kind byte, the player, the result).
int CWorldContextController::ForwardCanEnterJobMode(CGObjChar* pChar, DWORD dwKind,
                                                    WORD* pwResult)
{
    return static_cast<CGObjPC*>(pChar)->CanEnterJobMode((BYTE)dwKind, pwResult);
}

// sub_604E40 (slot 7): sub_529880.
int CWorldContextController::ForwardIsFreeForJobMode(CGObjChar* pChar)
{
    return static_cast<CGObjPC*>(pChar)->IsFreeForJobMode();
}

// sub_604E50 (slot 8): slot 403.
int CWorldContextController::ForwardSlot08(CGObjChar* pChar, int nValue)
{
    return static_cast<CGObjPC*>(pChar)->vf403((DWORD)nValue);
}

// sub_604FF0 (slot 9): slot 306.
int CWorldContextController::ForwardDie(CGObjChar* pChar)
{
    return pChar->DieDefault();
}

// sub_605140 (slot 10): slot 317.
int CWorldContextController::ForwardTakeDamage(CGObjChar* pChar, int nArg1, int nArg2,
                                               int nArg3, int nArg4, int nArg5)
{
    return pChar->TakeDamageDefault(nArg1, nArg2, nArg3, nArg4, nArg5);
}

// sub_605010 (slot 11): slot 415.
int CWorldContextController::ForwardSlot11(CGObjChar* pChar)
{
    return static_cast<CGObjPC*>(pChar)->vf415();
}
