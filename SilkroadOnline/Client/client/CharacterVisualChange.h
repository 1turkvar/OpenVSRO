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
};

C_ASSERT(sizeof(CharacterVisualChange::Condition)               == 0x0C);
C_ASSERT(offsetof(CharacterVisualChange::Condition, m_value)    == 0x04);
C_ASSERT(offsetof(CharacterVisualChange::Condition, m_field08)  == 0x08);
