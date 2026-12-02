#pragma once
#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LString, LWString (the real pooled SSO strings)

class CStringProcessW;        // gfx/gfxmainframe/StringProcessW.h (the wide token reader)
struct STRING_SEPARATORS_W;   // gfx/gfxmainframe/StringSeparatorsW.h

// CharacterVisualChange — enclosing scope for the visual-change condition types. Its nested Condition
// base (RTTI .?AUCondition@CharacterVisualChange@@, vftable 0x00D81AAC, 6 slots) and the CObject record
// (vftable 0xD81C34, 7 slots) are reconstructed here. The sibling/derived types Condition_Item /
// Condition_Avartar and CObjItem / CObjAvartar / CObjDefalutCloth / CObjTime (their own batches) derive
// these and override the factory/evaluator slots.
struct CharacterVisualChange
{
    // The match target inspected by the predicates; only its +0x04 id word is read.
    struct Target
    {
        int reserved_00;  // +0x00
        int id;           // +0x04  compared against Condition::m_value
    };

    // CharacterVisualChange::Condition (object extent 0x0C). Base of Condition_Item / Condition_Avartar.
    struct Condition
    {
        // 0x4E7F80: install the vptr and zero both fields. (IDA marks it dead; callers inline it.)
        Condition();

        // 0x4E7FB0 (vftable slot 0, scalar deleting destructor): reinstall the vptr; free via j__free
        // when the thunk's flags bit 0 is set.
        virtual ~Condition();

        // 0x4E8510 (slot 1): true when target and m_value are both set and target->id == m_value.
        virtual bool MatchesTag(const Target* target);

        // 0x4E84E0 (slot 2): identical predicate to MatchesTag (same body in the binary).
        virtual bool MatchesCondition(const Target* target);

        // 0x4E8540 (slot 3): base stub, returns 0 (derived classes override).
        virtual int LoadArguments(int param0, int param1);

        // 0x4E8550 (slot 4): base stub, returns 0.
        virtual int EvaluatePrimary(int param0);

        // 0x4E8560 (slot 5): base stub, returns 0.
        virtual int EvaluateSecondary(int param0);

        int m_value;    // +0x04  the id this condition matches against (0 = inactive)
        int m_field08;  // +0x08  zeroed by the constructor; meaning not established
    };

    // The visual record owned by CObject (built by the derived CreateVisualData factory and filled by
    // the token parser at 0x4EA570). Field names other than strVisual are provisional; the layout and
    // sizes are exact. Destroyed by a plain delete — the two LWString members tear themselves down.
    struct VisualData
    {
        BYTE     byFlag;        // +0x00  ReadInt truncated to a byte
        int      nValue04;      // +0x04  ReadInt
        int      nValue08;      // +0x08  ReadInt
        int      nValue0C;      // +0x0C  ReadInt
        int      nValue10;      // +0x10  ReadInt
        int      nResourceId;   // +0x14  name->id lookup of the first token (0 when token is L"xxx")
        LWString strVisual[2];  // +0x18, +0x34  [0] used when the target's secondary slot is off, [1] on
    };

    // The output record BuildVisualOutput fills for a caller. The caller owns/constructs it.
    struct VisualOutput
    {
        BYTE    byFlag;     // +0x00
        int     nField04;   // +0x04
        int     nField08;   // +0x08  seeded to -1
        int     dwID;       // +0x0C  copied from CObject::m_dwID
        int     nField10;   // +0x10
        LString strVisual;  // +0x14  the chosen visual name, converted to narrow
    };

    // The context passed to BuildVisualOutput. Only +0x04 (the visual target) is read.
    struct IVisualTarget;
    struct Context
    {
        int           reserved_00;  // +0x00
        IVisualTarget* pTarget;     // +0x04
    };

    // Foreign (unported) interface the context points at; BuildVisualOutput calls one slot on it. Modeled
    // as a typed vtable so the call reads as a named method, not raw slot arithmetic.
    struct IVisualTarget
    {
        struct Vtbl
        {
            void* slot00_12[13];                             // slots 0..12 (not used here)
            BOOL (__thiscall* UseSecondaryVisual)(IVisualTarget*);  // slot 13 (+0x34), BOOL, no args
        };
        const Vtbl* vfptr;  // +0x00
    };

    // CharacterVisualChange::CObject (RTTI .?AV...@CharacterVisualChange@@, vftable 0xD81C34, 7 slots,
    // object extent 0x10). Owns a polymorphic Condition and a VisualData record.
    class CObject
    {
    public:
        // 0x4E8440: install the vftable and zero the three fields. (IDA marks it dead; callers inline it.)
        CObject();

        // 0x4E9A10 / slot 0 scalar deleting destructor 0x4E9A20: reset the vptr and release the owned
        // condition + visual record via ReleaseOwnedData.
        virtual ~CObject();

        // slot 1 (0x4E87B0): ignores its argument, returns 0.
        virtual int RejectRequest(int request);

        // slot 2 (0x4EA860): build the visual output string for a context.
        virtual int BuildVisualOutput(const Context* pContext, VisualOutput* pOut);

        // slot 3 (0x4E8790): ignores its argument, returns 1.
        virtual int AcceptRequest(int request);

        // slot 4 (0x4E87A0): ignores its argument, returns 0. (Distinct slot from RejectRequest.)
        virtual int RejectSecondaryRequest(int request);

        // slot 5 (0xB436FD __purecall): derived factory, creates the owned Condition.
        virtual Condition* CreateCondition() = 0;

        // slot 6 (0xB436FD __purecall): derived factory, creates the owned visual-data record.
        virtual VisualData* CreateVisualData() = 0;

        // 0x4E87C0: evaluate the primary predicate of the owned condition (0 when there is none).
        int ApplyVisualChange(int nParam);

        // 0x4E87E0: evaluate the secondary predicate of the owned condition (0 when there is none).
        int RestoreVisualChange(int nParam);

        // 0x4E9950: release the owned condition and visual record; always returns 1.
        int ReleaseOwnedData();

        // 0x4ED440: load id + condition + visual data from the token reader; returns 1 on success.
        BOOL LoadFromTokens(int dwID, CStringProcessW* pStr, STRING_SEPARATORS_W* pStrEnd);

    public:
        int         m_dwID;         // +0x04  opaque 32-bit identifier
        Condition*  m_pCondition;   // +0x08  owned polymorphic condition
        VisualData* m_pVisualData;  // +0x0C  owned visual record
    };

    // CharacterVisualChange::CDataManagerCore — the visual-object table (RTTI
    // .?AVCDataManagerCore@CharacterVisualChange@@, vftable 0x00D81E44, 2 slots). Nested forward
    // declaration only; the full definition and the method bodies live in CDataManagerCore.h /
    // CDataManagerCore.cpp (one class per file).
    class CDataManagerCore;
};

C_ASSERT(sizeof(CharacterVisualChange::Condition)               == 0x0C);
C_ASSERT(offsetof(CharacterVisualChange::Condition, m_value)    == 0x04);
C_ASSERT(offsetof(CharacterVisualChange::Condition, m_field08)  == 0x08);
C_ASSERT(sizeof(CharacterVisualChange::VisualData)              == 0x50);
C_ASSERT(offsetof(CharacterVisualChange::VisualData, nResourceId) == 0x14);
C_ASSERT(offsetof(CharacterVisualChange::VisualData, strVisual)   == 0x18);
C_ASSERT(sizeof(CharacterVisualChange::VisualOutput)            == 0x30);
C_ASSERT(offsetof(CharacterVisualChange::VisualOutput, strVisual) == 0x14);
C_ASSERT(sizeof(CharacterVisualChange::CObject)                 == 0x10);
C_ASSERT(offsetof(CharacterVisualChange::CObject, m_dwID)        == 0x04);
C_ASSERT(offsetof(CharacterVisualChange::CObject, m_pCondition)  == 0x08);
C_ASSERT(offsetof(CharacterVisualChange::CObject, m_pVisualData) == 0x0C);
