#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObj;
class CMsg;

// The non-virtual helpers of GObj.cpp (the game object, CGObj). The class itself and its
// virtual slots are pending (GS19b); the callers use the free functions until then.
// Game_FindObjectByID / Game_FindPCByJID / Game_FindPCByCharID (GameServerExtern.h),
// Game_FindPCByName (GameWorldExtern.h), Game_RemoveObject (OpenMarket.h),
// GObjFactory_CreateNPC (GameExtern.h) and GObj_SendToRegion (FleaMarket.h) are defined in
// GObj.cpp as well.

// CGObj::GetTID (0x485C90, object in eax, buffer in edi): the TypeID of the reference object
// (record +0x34 -> reference data +0x18 -> WORD +0x80) into *pwTypeID. Without a record it is
// asserted, logged and *pwTypeID is 0.
const WORD* GObj_GetTID(CGObj* pObj, WORD* pwTypeID);

// ---------------------------------------------------------------------------------------------
// Provided by the owner of the object at +0x12C of a game object (set by CGObj slot 299,
// 0x484040; its class is not identified yet)

// slot 6 (+0x18): the packet for the region of the object.
void GObjRegionLink_Slot6(void* pLink, WORD wRegionID, CMsg* pMsg);
