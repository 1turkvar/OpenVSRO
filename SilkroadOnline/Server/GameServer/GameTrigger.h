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

// CGameTriggerAction (vftable 0xB07EB0, 6 slots). The members past CGameTriggerCommon come with
// the constructor's chunk.
class CGameTriggerAction : public CGameTriggerCommon
{
public:
    CGameTriggerAction();
    // CGameTriggerAction::dtor
    virtual ~CGameTriggerAction();
    // 0x67D920
    virtual void Clear();                                                   // 1
    virtual int Slot03() = 0;                                               // 3
    virtual int Slot04() = 0;                                               // 4
    // 0x685A60
    virtual int Slot05();                                                   // 5
};

// The actions whose destructors are in chunk 4: the vftable, CGameTriggerAction::Clear (not
// the class's own slot 1), then the base destructor.
class CGameTriggerAction_CREATEOBJECT_STRUCT : public CGameTriggerAction
{
public:
    // sub_683110 (from its vector deleting destructor and sub_689F60)
    virtual ~CGameTriggerAction_CREATEOBJECT_STRUCT();
};

class CGameTriggerAction_SWITCH_TELEPORT : public CGameTriggerAction
{
public:
    // sub_6842D0 (vector deleting 0x68C160; sub_68AC10)
    virtual ~CGameTriggerAction_SWITCH_TELEPORT();
    // slot 1: 0x683170 (CGameTriggerAction::vf01_wrap), slot 4: 0x685600 (later chunks)
};

// ---------------------------------------------------------------------------------------------
// A parameter of a trigger action (the vf05 readers of the CGameTriggerAction_* classes): the
// last three strings of a RefKeyValue4Str row (ValueCodeName128 / Value / Type of
// RefTriggerActionParam +0x20), the value read according to its type name.

struct CGameTriggerParam
{
    // sub_6826E0 (parameter in eax, float pushed): type "FLOAT32" (CompareStringA, system
    // locale, case-sensitive): atof of the value; 1, else 0.
    int GetFloat(float* pfOut) const;
    // sub_682750 (parameter in eax, string pushed): type "STRING": the value; 1, else 0.
    int GetString(std::string* pstrOut) const;

    std::string     m_strName;      // +00
    std::string     m_strValue;     // +1C
    std::string     m_strType;      // +38
};

C_ASSERT(FIELD_OFFSET(CGameTriggerParam, m_strValue) == 0x1C);
C_ASSERT(FIELD_OFFSET(CGameTriggerParam, m_strType) == 0x38);
