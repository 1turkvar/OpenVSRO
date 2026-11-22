#pragma once
#include <winsock2.h>
#include <windows.h>
#include <map>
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
    DWORD           m_dw3C;         // +3C the event type of an event (key of the event map)
};

C_ASSERT(FIELD_OFFSET(CGameTriggerCommon, m_str20) == 0x20);

C_ASSERT(FIELD_OFFSET(CGameTriggerCommon, m_dw3C) == 0x3C);

C_ASSERT(sizeof(CGameTriggerCommon) == 0x40);

class CGameTriggerEvent;

class CGameTriggerVariable;

// The trigger events of a game world layer by event type (CGameWorldLayer +0xD0; filled by
// CGameTrigger::LoadEvents, fired by CGameTrigger::FireEvents).
typedef std::multimap<DWORD, CGameTriggerEvent*> GameTriggerEventMap;

// The trigger variables by CodeName128 (CGameTrigger +0x160, CGameWorldLayer +0xE8, CGameWorld
// +0x40; CGameTriggerVariable::LoadVariables).
typedef std::map<std::string, CGameTriggerVariable*> GameTriggerVariableMap;

// The scope test of the variable lookups (CGameWorld::FindTriggerVariable,
// CGameWorldLayer::FindTriggerVariable): CompareStringA, user default locale (0x400),
// case-sensitive; the length of the literal is taken first.
inline BOOL TriggerScope_Equals(const std::string& strScope, const char* pszScope)
{
    int nLenScope = lstrlenA(pszScope);
    int nLen = lstrlenA(strScope.c_str());
    return CompareStringA(0x400, 0, strScope.c_str(), nLen, pszScope, nLenScope) == CSTR_EQUAL;
}
