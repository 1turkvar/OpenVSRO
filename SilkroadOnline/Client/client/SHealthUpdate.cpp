#include "SHealthUpdate.h"
#include "CICharactor.h"
#include "CIGIDObject.h"                        // GetGidObject (0x9C3220)

// --- unported callees (typed externs with their addresses) ------------------------------------------------
// Return a pending health update to its pool, applying its health to pOwner (lib:pool).
extern void (__thiscall* PoolReleaseHandle)(SHealthUpdate* pUpdate, CICharactor* pOwner);       // 0xA560B0

// 0xA56130
void SHealthUpdate::Release()
{
    if (nPendingHits-- != 1)
        return;
    CICharactor* pOwner = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwOwnerGID));
    if (pOwner)
        pOwner->ProcessHealthUpdates(this);
    else
        PoolReleaseHandle(this, NULL);
}
