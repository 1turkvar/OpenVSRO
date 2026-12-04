#pragma once

#include <windows.h>
#include "CObjChild.h"

// CEntityManager (RTTI .?AVCEntityManager@@, vftable 0xE090FC, 9 slots; sizeof 0x48 -- the factory
// 0xBA3B80; entitymanager.cpp). NOT PORTED YET: declarations only, for the callers that reach its
// two own virtual slots (CGame::Shutdown). Base CObjChild at +0 (slots 0..6); the members
// (+0x20 next id, +0x24 active map<DWORD, CIEntity*>, +0x30 deferred map, +0x3C locked byte, +0x40
// capacity 10000, +0x44 id buffer) are not declared here.
class CEntityManager : public CObjChild
{
public:
    // slot 7 (0xBA2820, index ResetEntityMaps)
    virtual void ResetEntityMaps();
    // slot 8 (0xBA3B70 -> 0xBA3A30): defer the removal of every active entity, then destroy the
    // deferred ones. 1.
    virtual char Clear();

private:
    CEntityManager();                                   // not declared for construction here
    CEntityManager(const CEntityManager&);              // not defined
    CEntityManager& operator=(const CEntityManager&);   // not defined
};

// 0x0110F7D8: the entity manager.
extern CEntityManager* g_pEntityManager;
