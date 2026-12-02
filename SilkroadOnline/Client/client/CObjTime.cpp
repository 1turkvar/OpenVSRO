#include "CObjTime.h"

#include <new>   // ::operator new

#include "CharacterVisualChangeForeign.h"   // char-list globals, entity view, Condition_Time view

typedef CharacterVisualChange::Condition   Condition;
typedef CharacterVisualChange::VisualData  VisualData;

// 0x4E8390: CharacterVisualChange::Condition_GameTime constructor (Condition_* batch; vftable
// 0xD81BFC, object extent 0x20, m_value = 7). Collapses to `new Condition_GameTime` once that lands.
extern void (__thiscall* Condition_GameTime_ctor)(void* pThis);   // 0x4E8390

// 0x4E9D20
CharacterVisualChange::CObjTime::CObjTime()
{
}

// 0x4E9D40 (vftable slot 5)
Condition* CharacterVisualChange::CObjTime::CreateCondition()
{
    void* pMem = ::operator new(0x20);   // sizeof(Condition_GameTime)
    if (!pMem)
        return 0;
    Condition_GameTime_ctor(pMem);
    return reinterpret_cast<Condition*>(pMem);
}

// 0x4EA490 (vftable slot 6)
VisualData* CharacterVisualChange::CObjTime::CreateVisualData()
{
    return new VisualData;
}

// 0x4E93C0 (vftable slot 1): on a game-time range transition, apply or restore this object's visual
// across every live character in the global list. pGameTime is the current game-time condition.
int CharacterVisualChange::CObjTime::RejectRequest(const Condition* pGameTime)
{
    SConditionTimeView* pCond = reinterpret_cast<SConditionTimeView*>(m_pCondition);

    // BUG: the binary evaluates the match before the null tests below, so a null m_pCondition would
    // crash inside MatchesTimeRange (MatchesTag reads this->m_value). In practice a CObjTime always
    // owns a Condition_GameTime, so m_pCondition is set. Kept for behaviour-equivalence.
    int nInRange = Condition_Time_MatchesTimeRange(m_pCondition, pGameTime);
    if (!pGameTime || !m_pCondition || pCond->dwLastState == nInRange)
        return 0;   // no transition -> nothing to do

    // Walk the global intrusive character list with the client's safe-iteration cursor protocol.
    g_dwCharListFlags &= ~1u;
    g_pCharListCursor = g_pCharListHead;
    SCharEntityNode* pNode = g_pCharListHead;
    while (pNode)
    {
        SCharacterEntityView* pEnt = EntityFromCharListNode(pNode);
        if (pEnt)   // tautological entity-non-null test in the binary (node == &entity->listNode)
        {
            if (sub_B94B90(pEnt, &g_ClassDescCCObjCharacterEntity) == 1)
            {
                const Context* pChar = pEnt->pCharacter;
                if (pChar && CCObjCharacter_HasVisualSlot(pChar, pCond->dwSlotKey) == 1)
                {
                    if (nInRange == 1)
                        sub_A609F0(pChar, m_dwID, 0);   // apply the visual
                    else
                        sub_A5FB90(pChar, m_dwID, 0);   // restore the visual
                    CallCharacterRefresh(pChar);        // pChar virtual slot 8 (+0x20)
                    if (pEnt->bFlag == 1)
                        sub_A5AC80(pChar, 1, 0.0f);
                }
            }
            pNode = g_pCharListCursor;   // re-read: callbacks above may have advanced the cursor
        }
        if (g_dwCharListFlags & 1)
            g_dwCharListFlags &= ~1u;    // current node was removed during a callback; already advanced
        else
        {
            pNode = pNode->pNext;
            g_pCharListCursor = pNode;
        }
    }

    pCond->dwLastState = nInRange;
    return 1;
}
