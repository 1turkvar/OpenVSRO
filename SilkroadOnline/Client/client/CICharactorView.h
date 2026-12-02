#pragma once

// CICharactorView.h: a minimal typed view of the unported game character class CICharactor and the two
// foreign sub-objects the CharacterVisualChange::Condition_* evaluators reach through it. Only the
// fields and members those evaluators touch are modelled; the member calls follow the same typed
// function-pointer idiom as CharacterVisualChangeForeign.h (VC8 forbids __thiscall on a free function,
// so each thiscall member is a pointer whose first parameter is the ECX receiver). Each entry carries
// its binary address and owner. Replace this header with the real CICharactor header once it is ported.
//
// This is deliberately NOT the same as CharacterVisualChange::Context (the CCObjCharacter equipment
// view at 0xA5xxxx used by the CObject factory slots): the evaluators here use the 0x9Cxxxx member set
// and the +0x9C / +0x76C fields, which no caller in scope ties to the Context view.

#include <windows.h>   // BYTE, WORD, DWORD
#include <stddef.h>    // offsetof

// The foreign effect manager returned by the global accessor; only its one apply entry point is called.
struct SEffectManagerView;

// IVisualModel: the renderable model hanging off the character's visual record. Only vtable slot 19
// (+0x4C) is called (by Condition_SkillCodeName::EvaluateSecondary); its name/return are unknown, so it
// is modelled as void. Typed vtable view, same idiom as CharacterVisualChange::IVisualTarget.
struct IVisualModel
{
    struct Vtbl
    {
        void* slot00_18[19];                          // slots 0..18 (not used here)
        void (__thiscall* Slot19)(IVisualModel*);     // slot 19 (+0x4C)
    };
    const Vtbl* vfptr;   // +0x00
};

// SCharVisual: the character's visual record (CICharactor::pVisual @ +0x9C). Only pModel (+0x04) is read.
struct SCharVisual
{
    int          reserved_00;   // +0x00
    IVisualModel* pModel;       // +0x04
};

// CICharactor: the game character passed to the Condition_* evaluators. Unported; only the two fields
// the evaluators read are named. No sizeof claim (used only through a pointer).
struct CICharactor
{
    BYTE         reserved_000[0x9C];        // +0x000 .. +0x09B
    SCharVisual* pVisual;                   // +0x09C  the visual record (NULL when none)
    BYTE         reserved_0A0[0x76C - 0xA0];// +0x0A0 .. +0x76B
    DWORD        dwVisualId;                // +0x76C  current applied visual id (0 = none)
};
C_ASSERT(offsetof(CICharactor, pVisual)    == 0x09C);
C_ASSERT(offsetof(CICharactor, dwVisualId) == 0x76C);

// --- CICharactor thiscall members (this = the character) --------------------------------------------
// 0x9C9630 / 0x9C9650: set / toggle a bit in the character's visual-flags word (+0x768); when the bit
// argument is 1 they also drive a visual refresh (0x9C92A0) internally.
extern void (__thiscall* CICharactor_AddVisualFlags)(CICharactor* pChar, DWORD dwFlag);     // 0x9C9630
extern void (__thiscall* CICharactor_ToggleVisualFlags)(CICharactor* pChar, DWORD dwFlag);  // 0x9C9650
// 0x9CD2B0: remove a visual resource by id. CICharactor member (this = char); the index lists it as a
// free function with no resolved owner name, so the sub_ identifier is kept.
extern void (__thiscall* sub_9CD2B0)(CICharactor* pChar, int nResourceId);                  // 0x9CD2B0
// 0x9CD050: finish applying a visual resource (this = char, argument = the effect manager). Same
// unresolved-name case, sub_ identifier kept.
extern void (__thiscall* sub_9CD050)(CICharactor* pChar, SEffectManagerView* pMgr);         // 0x9CD050

// --- the foreign effect manager ---------------------------------------------------------------------
// 0xA54020: begin applying a visual resource. Effect-manager member (this = manager); the index lists
// it as a free function with no resolved owner, so the sub_ identifier is kept.
extern void (__thiscall* sub_A54020)(SEffectManagerView* pMgr, int nZero, CICharactor* pChar,
                                     int nResourceId, int nArg3, int nArg4, int nArg5);      // 0xA54020
// 0x110A820: data-section function pointer returning the global effect manager (no arguments).
extern SEffectManagerView* (__cdecl* g_pfnGetEffectMgr)();                                   // 0x110A820
