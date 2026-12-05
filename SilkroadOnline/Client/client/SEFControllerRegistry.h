#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"

struct SEERuntimeClass;

// SEFControllerRegistry (no RTTI; global object 0x01119E28, filled by the EasyFx start-up 0xCA0500
// through 0xCA0180 / 0xCA0300). The controller classes the effect tool can put on a stored effect
// node: by registry name ("NormalTimeLife", "Program", "LinkMode", ...) their runtime class and sort
// order, by runtime class their registry name, the names per category ("Basic", "Position",
// "Decoration") and per name the controllers that exclude each other.
struct SEFControllerRegistry
{
    // A registered controller class (the value of m_types).
    struct SType
    {
        const SEERuntimeClass*  pClass;     // +00
        DWORD                   dwOrder;    // +04 becomes CEFController::m_sortKey
    };

    LMap<LString, SType>::Type                      m_types;        // +00
    LMap<const SEERuntimeClass*, LString>::Type     m_names;        // +0C
    LMap<LString, LList<LString>::Type>::Type       m_categories;   // +18
    LMap<LString, LList<LString>::Type>::Type       m_exclusions;   // +24
};

C_ASSERT(sizeof(SEFControllerRegistry::SType) == 8);
C_ASSERT(offsetof(SEFControllerRegistry, m_names)      == 0x0C);
C_ASSERT(offsetof(SEFControllerRegistry, m_exclusions) == 0x24);
C_ASSERT(sizeof(SEFControllerRegistry) == 0x30);

// 0x01119E28
extern SEFControllerRegistry g_EFControllerRegistry;

// 0x01119EAC: non-zero in the effect tool (controller mode): stored objects load and keep their
// controllers. The game passes 0 to the EasyFx start-up, so the controller blocks are skipped.
extern BOOL g_bEFControllerMode;
