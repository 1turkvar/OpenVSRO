#pragma once
#include <winsock2.h>
#include <windows.h>
#include <string>

// GameTrigger.h: the game triggers of the game worlds (CGameTriggerCommon 0xB07E4C and its
// events / conditions / actions, the trigger variables and the parameters of an action). Only
// the members of the ported chunks are defined; the layouts past the known fields and the
// other slots come with later chunks.

// ---------------------------------------------------------------------------------------------
// CGameTriggerCommon (vftable 0xB07E4C, 3 slots): the base of CGameTriggerEvent,
// CGameTriggerCondition and CGameTriggerAction.

class CGameTriggerCommon
{
public:
    // sub_67D100 (__stdcall; the constructors of CGameTriggerAction / ...Condition / ...Event):
    // the members, then Clear (slot 1, called directly).
    CGameTriggerCommon();
    // 0x67D2D0 (scalar deleting)
    virtual ~CGameTriggerCommon();                                          // 0
    // 0x67D220
    virtual void Clear();                                                   // 1
    // 0x67D250
    virtual int Slot02();                                                   // 2

public:
    std::string     m_strName;      // +04
    std::string     m_str20;        // +20
    DWORD           m_dw3C;         // +3C
};

C_ASSERT(FIELD_OFFSET(CGameTriggerCommon, m_str20) == 0x20);

C_ASSERT(FIELD_OFFSET(CGameTriggerCommon, m_dw3C) == 0x3C);
