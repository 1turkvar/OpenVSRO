#pragma once
#include <windows.h>
#include <stddef.h>

// CharacterVisualChange — enclosing scope for the visual-change condition types. Only its nested
// Condition base is reconstructed here (RTTI .?AUCondition@CharacterVisualChange@@, vftable 0x00D81AAC,
// 6 slots). The sibling types Condition_Item / Condition_Avartar (their own batches) derive Condition.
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

    // CharacterVisualChange::CObject (RTTI .?AV...@CharacterVisualChange@@, vftable 0xD81C34, 7 slots,
    // object extent 0x10). Owns a polymorphic Condition and an opaque 0x50-byte visual-data record.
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

        // slot 2 (0x4EA860): build the visual output string for a context. DEFERRED (body not defined
        // here): crosses the foreign context interface slot 13 and the unresolved 0x50 visual record;
        // declared only to hold the exact vtable slot order.
        virtual int BuildVisualOutput(void* context, void* output);

        // slot 3 (0x4E8790): ignores its argument, returns 1.
        virtual int AcceptRequest(int request);

        // slot 4 (0x4E87A0): ignores its argument, returns 0. (Distinct slot from RejectRequest.)
        virtual int RejectSecondaryRequest(int request);

        // slot 5 (0xB436FD __purecall): derived factory, creates the owned Condition.
        virtual Condition* CreateCondition() = 0;

        // slot 6 (0xB436FD __purecall): derived factory, creates the owned visual-data record.
        virtual void* CreateVisualData() = 0;

        // 0x4E9950: release the owned condition and visual record. DEFERRED (body not defined here):
        // frees the two 0x1C strings inside the unresolved 0x50 visual record.
        int ReleaseOwnedData();

        // 0x4ED440: load id + condition + visual data from a token pair. DEFERRED (body not defined
        // here): invokes the derived factories and the foreign token parsers.
        int LoadFromTokens(int id, const wchar_t* pStr, const wchar_t* pStrEnd);

    public:
        int        m_dwID;         // +0x04  opaque 32-bit identifier
        Condition* m_pCondition;   // +0x08  owned polymorphic condition
        void*      m_pVisualData;  // +0x0C  owned opaque 0x50-byte visual record (type unresolved)
    };
};

C_ASSERT(sizeof(CharacterVisualChange::Condition)               == 0x0C);
C_ASSERT(offsetof(CharacterVisualChange::Condition, m_value)    == 0x04);
C_ASSERT(offsetof(CharacterVisualChange::Condition, m_field08)  == 0x08);
C_ASSERT(sizeof(CharacterVisualChange::CObject)                 == 0x10);
C_ASSERT(offsetof(CharacterVisualChange::CObject, m_dwID)        == 0x04);
C_ASSERT(offsetof(CharacterVisualChange::CObject, m_pCondition)  == 0x08);
C_ASSERT(offsetof(CharacterVisualChange::CObject, m_pVisualData) == 0x0C);
