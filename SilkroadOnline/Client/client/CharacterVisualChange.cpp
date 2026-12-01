#include "CharacterVisualChange.h"

// 0x4E7F80
CharacterVisualChange::Condition::Condition()
{
    // vptr install is compiler-emitted; the body zeroes both fields (stores at +0x04 and +0x08).
    m_value   = 0;
    m_field08 = 0;
}

// 0x4E7FB0 (vftable slot 0, scalar deleting destructor)
CharacterVisualChange::Condition::~Condition()
{
    // Reinstall the vptr only (compiler-emitted); no field teardown. The scalar deleting thunk frees
    // this through j__free when its flags bit 0 is set.
}

// 0x4E8510 (vftable slot 1)
bool CharacterVisualChange::Condition::MatchesTag(const Target* target)
{
    if ( target && m_value )
    {
        if ( target->id == m_value )
            return true;
    }
    return false;
}

// 0x4E84E0 (vftable slot 2) — same predicate body as MatchesTag in the binary.
bool CharacterVisualChange::Condition::MatchesCondition(const Target* target)
{
    if ( target && m_value )
    {
        if ( target->id == m_value )
            return true;
    }
    return false;
}

// 0x4E8540 (vftable slot 3)
int CharacterVisualChange::Condition::LoadArguments(int param0, int param1)
{
    return 0;
}

// 0x4E8550 (vftable slot 4)
int CharacterVisualChange::Condition::EvaluatePrimary(int param0)
{
    return 0;
}

// 0x4E8560 (vftable slot 5)
int CharacterVisualChange::Condition::EvaluateSecondary(int param0)
{
    return 0;
}
