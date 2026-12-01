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

// ---- CharacterVisualChange::CObject ----

// 0x4E8440
CharacterVisualChange::CObject::CObject()
{
    // vptr install is compiler-emitted; the body zeroes the three fields.
    m_dwID        = 0;
    m_pCondition  = 0;
    m_pVisualData = 0;
}

// 0x4E9A10 (slot 0 scalar deleting destructor 0x4E9A20)
CharacterVisualChange::CObject::~CObject()
{
    // Reset the vptr to CObject (compiler-emitted) and release the owned data.
    ReleaseOwnedData();
}

// 0x4E87B0 (slot 1): ignores its argument, returns 0.
int CharacterVisualChange::CObject::RejectRequest(int request)
{
    return 0;
}

// 0x4E8790 (slot 3): ignores its argument, returns 1.
int CharacterVisualChange::CObject::AcceptRequest(int request)
{
    return 1;
}

// 0x4E87A0 (slot 4): ignores its argument, returns 0.
int CharacterVisualChange::CObject::RejectSecondaryRequest(int request)
{
    return 0;
}

// Slot 2 BuildVisualOutput (0x4EA860), ReleaseOwnedData (0x4E9950) and LoadFromTokens (0x4ED440) are
// DEFERRED: their bodies cross the unresolved 0x50-byte visual record type, its two embedded 0x1C
// strings, the Condition deleting-destructor vcall, the foreign context interface slot 13, and the
// foreign token parsers (0x4EA570 record parser, 0x4ED040 condition parser). Declared in the header to
// hold the exact vtable slot order; bodies land once the visual-record type and parsers are resolved.
