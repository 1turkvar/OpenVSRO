#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "SR_GameServer/GObj.h"

// GEventDaemon.h: CGEventDaemon (vftable 0xB023C4, 300 slots), the event daemon game object
// (linked in CClassLink<CGEventDaemon> 0xC826E0 .., pooled at 0xD15588). The full layout and
// the overridden slots come with a later chunk; declared here are the base and the fields of
// its leaf functions.
class CGEventDaemon : public CGObj
{
public:
    // sub_611FD0 (daemon in eax; sub_6121A0 = EventDaemon_FindByName): the first entry of the
    // vector<DWORD> +0x164 of the daemon (first +0x168), 0 when it is empty.
    DWORD GetFirst164();                                        // 0x611FD0

public:
    BYTE                m_ab14C[0x164 - 0x14C];
    std::vector<DWORD>  m_vec164;           // +164
};

C_ASSERT(FIELD_OFFSET(CGEventDaemon, m_vec164) == 0x164);
