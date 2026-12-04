#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LMap
#include "CObjChild.h"

class CIEntity;

// CEntityManager (RTTI .?AVCEntityManager@@, vftable 0xE090FC, 9 slots; sizeof 0x48 -- the factory
// 0xBA3B80; entitymanager.cpp). NOT PORTED YET: declarations only, for the callers that reach its
// two own virtual slots (CGame::Shutdown) and the active-entity count (CGame::RenderOverlay). Base
// CObjChild at +0 (slots 0..6).
class CEntityManager : public CObjChild
{
public:
    DWORD                            m_dwNextId;       // +0x20 next id
    LMap<DWORD, CIEntity*>::Type     m_mapActive;      // +0x24 the active entities by id
    LMap<DWORD, CIEntity*>::Type     m_mapDeferred;    // +0x30 entities whose removal is deferred
    BYTE                             m_bLocked;        // +0x3C
    BYTE                             m_abReserved3D[3];
    DWORD                            m_dwCapacity;     // +0x40 10000
    DWORD*                           m_pIdBuffer;      // +0x44

public:
    // slot 7 (0xBA2820, index ResetEntityMaps): clear both entity maps and the lock flag (and the two
    // globals 0x0110F860 / 0x0110F864). The argument is not read (CGame::LoadGameData passes 30000). 1.
    virtual char ResetEntityMaps(DWORD dwUnused);
    // slot 8 (0xBA3B70 -> 0xBA3A30): defer the removal of every active entity, then destroy the
    // deferred ones. 1.
    virtual char Clear();

private:
    CEntityManager();                                   // not declared for construction here
    CEntityManager(const CEntityManager&);              // not defined
    CEntityManager& operator=(const CEntityManager&);   // not defined
};

C_ASSERT(sizeof(CEntityManager) == 0x48);
C_ASSERT(offsetof(CEntityManager, m_mapActive)   == 0x24);
C_ASSERT(offsetof(CEntityManager, m_mapDeferred) == 0x30);
C_ASSERT(offsetof(CEntityManager, m_dwCapacity)  == 0x40);

// 0x0110F7D8: the entity manager.
extern CEntityManager* g_pEntityManager;
