#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "SR_GameServer/GObjNPC.h"

class CByteStream;
class CGameWorldMgr;
class CGCharSkillBlock;
class CGuild;
class CMsg;
class CSiegeFortressMgr;

// GObjSiegeBase.h: what the siege objects (GObjSiegeObject.h) and the siege structures
// (GObjSiegeStruct.h) need from the parts they are built on. CGObjNPC is in GObjNPC.h.

// ---------------------------------------------------------------------------------------------
// Provided by the other parts

// GS86, fortress ID in eax, the manager and the ID pushed:
// sub_635130: the siege object of the fortress is saved (Initialize_15, asserted without one);
// sub_635100: the siege object is removed (Initialize_14);
// sub_634F90: the structure of the RefEventStructID is saved (Initialize_22).
// CSiegeFortressMgr::SaveObject (SiegeFortress.h).
// CSiegeFortressMgr::RemoveObject (SiegeFortress.h).
// CSiegeFortressMgr::SaveStruct (SiegeFortress.h).

// sub_5F86C0 (GS77, manager in ecx): the packet to the players of the game world and layer.
// CGameWorldMgr::SendToWorldLayer: GameWorldMgr.h.

// ---------------------------------------------------------------------------------------------
// Shared by both siege classes

// GObjSiegeStruct.cpp:

