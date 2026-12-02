#include "CharacterVisualChange.h"

#include "BSLib/BSDebug.h"                          // BS_ASSERT / BSAssertDialog
#include "gfx/gfxmainframe/StringProcessW.h"        // CStringProcessW
#include "gfx/gfxmainframe/StringSeparatorsW.h"     // STRING_SEPARATORS_W
#include "StringConvert.h"                          // WideToLString

// The two token parsers are still unported (index owner ?, pending): one drives the Condition's
// LoadArguments (vftable slot 3), the other fills a VisualData record. They are thiscall functions on
// the created sub-object; keep their binary linkage symbols with the owner noted, as the rules allow for
// genuinely-unresolved callees. They collapse into real methods once their owners land.
extern BOOL (__thiscall* sub_4ED040)(CharacterVisualChange::Condition* pCondition,
                                     CStringProcessW* pStr, STRING_SEPARATORS_W* pStrEnd);   // 0x4ED040
extern BOOL (__thiscall* sub_4EA570)(CharacterVisualChange::VisualData* pVisualData,
                                     CStringProcessW* pStr, STRING_SEPARATORS_W* pStrEnd);   // 0x4EA570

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
bool CharacterVisualChange::Condition::MatchesTag(const Condition* pOther)
{
    if ( pOther && m_value )
    {
        if ( pOther->m_value == m_value )
            return true;
    }
    return false;
}

// 0x4E84E0 (vftable slot 2) — same predicate body as MatchesTag in the binary.
bool CharacterVisualChange::Condition::MatchesCondition(const Condition* pOther)
{
    if ( pOther && m_value )
    {
        if ( pOther->m_value == m_value )
            return true;
    }
    return false;
}

// 0x4E8540 (vftable slot 3): base stub, returns false.
bool CharacterVisualChange::Condition::LoadArguments(const LVector<int>::Type* pInts,
                                                     const LVector<LWString>::Type* pTokens)
{
    return false;
}

// 0x4E8550 (vftable slot 4): base stub, returns 0.
int CharacterVisualChange::Condition::EvaluatePrimary(CICharactor* pChar)
{
    return 0;
}

// 0x4E8560 (vftable slot 5): base stub, returns 0.
int CharacterVisualChange::Condition::EvaluateSecondary(CICharactor* pChar)
{
    return 0;
}

// ---- CharacterVisualChange::VisualData ----

// 0x4EA1D0: zero the six scalar fields; the two LWString members default-construct empty. The binary
// then calls LWString::assign(L"", 0) twice, a no-op on an already-empty SSO string. Shared owner for
// the derived CObj* CreateVisualData factories (each does `new VisualData`).
CharacterVisualChange::VisualData::VisualData()
    : byFlag(0), nValue04(0), nValue08(0), nValue0C(0), nValue10(0), nResourceId(0)
{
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

// 0x4E87B0 (slot 1): ignores the game-time condition, returns 0.
int CharacterVisualChange::CObject::RejectRequest(const Condition* pGameTime)
{
    return 0;
}

// 0x4E8790 (slot 3): ignores the queried character, returns 1.
int CharacterVisualChange::CObject::AcceptRequest(const Context* pChar)
{
    return 1;
}

// 0x4E87A0 (slot 4): ignores the queried character, returns 0.
int CharacterVisualChange::CObject::RejectSecondaryRequest(const Context* pChar)
{
    return 0;
}

// 0x4E87C0: primary predicate of the owned condition (Condition vslot 4), 0 when there is none.
int CharacterVisualChange::CObject::ApplyVisualChange(CICharactor* pChar)
{
    if ( !m_pCondition )
        return 0;
    return m_pCondition->EvaluatePrimary(pChar);
}

// 0x4E87E0: secondary predicate of the owned condition (Condition vslot 5), 0 when there is none.
int CharacterVisualChange::CObject::RestoreVisualChange(CICharactor* pChar)
{
    if ( !m_pCondition )
        return 0;
    return m_pCondition->EvaluateSecondary(pChar);
}

// 0x4E9950: release the owned condition (via its virtual dtor) and the visual record; always returns 1.
int CharacterVisualChange::CObject::ReleaseOwnedData()
{
    if ( m_pCondition )
    {
        delete m_pCondition;          // Condition vslot 0, scalar deleting destructor
        m_pCondition = 0;
    }
    if ( m_pVisualData )
    {
        delete m_pVisualData;         // tears down the two embedded LWString members, then frees
        m_pVisualData = 0;
    }
    return 1;
}

// 0x4EA860 (vftable slot 2): fill pOut from the chosen visual string. The caller owns pOut.
int CharacterVisualChange::CObject::BuildVisualOutput(const Context* pContext, VisualOutput* pOut)
{
    pOut->byFlag      = 0;
    pOut->nField04    = 0;
    pOut->nField08    = -1;
    pOut->nField10    = 0;
    pOut->dwID        = 0;
    pOut->strVisual.erase();          // original assigns an empty range, i.e. clears the string

    if ( !m_pCondition || !pContext || !m_pVisualData )
        return 0;

    pOut->dwID = m_dwID;

    // Pick the secondary visual when the target asks for it (foreign interface, slot 13).
    const bool bSecondary = pContext->pTarget->vfptr->UseSecondaryVisual(pContext->pTarget) != FALSE;
    pOut->strVisual = WideToLString(m_pVisualData->strVisual[bSecondary ? 1 : 0]);
    return 1;
}

// 0x4ED440: load id + condition + visual data from the token reader; 1 on success.
BOOL CharacterVisualChange::CObject::LoadFromTokens(int dwID, CStringProcessW* pStr,
                                                    STRING_SEPARATORS_W* pStrEnd)
{
    // Original source file/line: CharacterVisualChangeManager.cpp lines 645/646.
    BS_ASSERT( NULL != pStr );
    BS_ASSERT( NULL != pStrEnd );

    m_dwID = dwID;

    // A null-created sub-object is skipped and still counts as success ("xxx" is the empty-field sentinel).
    m_pCondition = CreateCondition();
    if ( m_pCondition && !sub_4ED040(m_pCondition, pStr, pStrEnd) )
        return 0;

    m_pVisualData = CreateVisualData();
    if ( m_pVisualData && !sub_4EA570(m_pVisualData, pStr, pStrEnd) )
        return 0;

    return 1;
}
