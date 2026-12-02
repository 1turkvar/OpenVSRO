#pragma once

// CharacterVisualChangeForeign.h: typed externs and offset views for the unported game objects that
// the CharacterVisualChange::CObj* factory subclasses reach into. Each entry carries its binary
// address and owner. The CCObjCharacter_* and Condition_Time_* entries are thiscall members modelled
// as function pointers (same pattern as CharacterVisualChange.cpp's sub_4ED040 / sub_4EA570); the
// sub_* entries keep their index names because the index resolves no owner. They collapse into real
// methods once CCObjCharacter / CItemData / CharacterVisualChange::Condition_Time land.

#include <windows.h>                 // BYTE, WORD, DWORD
#include <stddef.h>                  // offsetof

#include "CharacterVisualChange.h"   // Context, Condition
#include "Data/RefShopLookups.h"     // SItemDataView, g_GlobalDataManager (0x93F5F0 item lookup)

// --- CCObjCharacter member queries (thiscall; `this` = the queried character = Context view) --------
extern DWORD (__thiscall* CCObjCharacter_FindEquipmentSlot)(const CharacterVisualChange::Context* pChar, DWORD dwVisualId);          // 0xA5BFE0
extern int   (__thiscall* CCObjCharacter_IsAlternateAppearanceActive)(const CharacterVisualChange::Context* pChar);                  // 0xA5BE70
extern int   (__thiscall* CCObjCharacter_IsEquipmentVisualChanged)(const CharacterVisualChange::Context* pChar, DWORD dwVisualId);   // 0xA5FD70
extern int   (__thiscall* CCObjCharacter_GetEquipmentVariant)(const CharacterVisualChange::Context* pChar, DWORD dwSlot);            // 0xA5BB90
extern int   (__thiscall* CCObjCharacter_FindVisualKey)(const CharacterVisualChange::Context* pChar, DWORD dwVisualId);              // 0xA5D950
extern int   (__thiscall* CCObjCharacter_HasVisualSlot)(const CharacterVisualChange::Context* pChar, DWORD dwSlotKey);               // 0xA5E1F0

// CItemData::HasRequiredReference (owner unresolved in the index; real name kept, address noted).
extern int   (__thiscall* CItemData_HasRequiredReference)(const SItemDataView* pItem);                                              // 0x973640, owner ?

// CharacterVisualChange::Condition_Time::MatchesTimeRange: MatchesTag(pGameTime) ? in-range(WORDs
// +0x14/+0x16) : 0. Non-virtual thiscall on the owned Condition_GameTime; the Condition_* batch owns
// the class (vftable 0xD81BFC).
extern int   (__thiscall* Condition_Time_MatchesTimeRange)(const CharacterVisualChange::Condition* pCond,
                                                           const CharacterVisualChange::Condition* pGameTime);                       // 0x4E8F10

// --- Free helpers (index lists them as free functions, no owner) ------------------------------------
// CCObjCharacter::GetEquippedItemData (thiscall(pChar, slot) -> CItemData*).
extern SItemDataView* (__thiscall* sub_A5BBD0)(const CharacterVisualChange::Context* pChar, DWORD dwSlot);                           // 0xA5BBD0
// Apply / restore a character's visual change (thiscall(pChar, visualId, 0)).
extern void (__thiscall* sub_A609F0)(const CharacterVisualChange::Context* pChar, DWORD dwVisualId, int nZero);                      // 0xA609F0
extern void (__thiscall* sub_A5FB90)(const CharacterVisualChange::Context* pChar, DWORD dwVisualId, int nZero);                      // 0xA5FB90
// Post-change refresh (thiscall(pChar, 1, 0.0f)).
extern void (__thiscall* sub_A5AC80)(const CharacterVisualChange::Context* pChar, int nMode, float fParam);                         // 0xA5AC80
// IsKindOf (thiscall(pEntity, pClassDescriptor) -> BYTE).
struct SCharacterEntityView;
extern BYTE (__thiscall* sub_B94B90)(const SCharacterEntityView* pEntity, const void* pClassDescriptor);                            // 0xB94B90

// RTTI/class descriptor identifying CCObjCharacter-bearing entities (IsKindOf argument). 0xEF1BC0.
extern const int g_ClassDescCCObjCharacterEntity;   // 0xEF1BC0 (unk_EF1BC0)

// --- The global intrusive list of character entities walked by CObjTime::RejectRequest -------------
// The list threads a node embedded at CCharacterEntity+0x274; the head/cursor hold node pointers and
// node->pNext advances. g_dwCharListFlags bit 0 means "the current node was removed during a callback"
// (its cursor was already advanced), the client's safe-iteration protocol.
struct SCharEntityNode
{
    DWORD            reserved_00[3];   // +0x00 .. +0x08
    SCharEntityNode* pNext;            // +0x0C
};
C_ASSERT(offsetof(SCharEntityNode, pNext) == 0x0C);

struct SCharacterEntityView
{
    BYTE  reserved_000[0x9C];                               // +0x000 .. +0x09B
    const CharacterVisualChange::Context* pCharacter;      // +0x09C  owned character (NULL when none)
    BYTE  reserved_0A0[0x1D];                               // +0x0A0 .. +0x0BC
    BYTE  bFlag;                                            // +0x0BD  extra post-change refresh flag
    BYTE  reserved_0BE[0x1B6];                              // +0x0BE .. +0x273
    SCharEntityNode listNode;                              // +0x274  intrusive list hook
};
C_ASSERT(offsetof(SCharacterEntityView, pCharacter) == 0x09C);
C_ASSERT(offsetof(SCharacterEntityView, bFlag)      == 0x0BD);
C_ASSERT(offsetof(SCharacterEntityView, listNode)   == 0x274);

extern SCharEntityNode* g_pCharListHead;     // 0xEC4CEC
extern SCharEntityNode* g_pCharListCursor;   // 0xEC4CF4
extern DWORD            g_dwCharListFlags;    // 0xEC4CF8  bit0 = current node removed during a callback

// Recover the entity that owns an intrusive list node (container_of at the +0x274 hook).
inline SCharacterEntityView* EntityFromCharListNode(SCharEntityNode* pNode)
{
    return reinterpret_cast<SCharacterEntityView*>(
        reinterpret_cast<char*>(pNode) - offsetof(SCharacterEntityView, listNode));
}

// --- The owned character's own virtual refresh (slot 8, +0x20): called after a visual change -------
// Typed vtable view (same idiom as CharacterVisualChange::IVisualTarget), since the class is unported.
struct SCharacterRefreshVtbl
{
    void* slot00_07[8];                                                               // slots 0..7
    void (__thiscall* RefreshVisuals)(const CharacterVisualChange::Context*);         // slot 8 (+0x20)
};
struct SCharacterRefreshDispatch { const SCharacterRefreshVtbl* vfptr; };            // +0x00 vptr

inline void CallCharacterRefresh(const CharacterVisualChange::Context* pChar)
{
    reinterpret_cast<const SCharacterRefreshDispatch*>(pChar)->vfptr->RefreshVisuals(pChar);
}

// --- Typed view of the owned Condition_Time / Condition_GameTime sub-object -------------------------
// The Condition_* batch owns the real class (vftable 0xD81BFC). Only the fields CObjTime reads here
// are named; extends CharacterVisualChange::Condition (object extent 0x0C) to total 0x20.
struct SConditionTimeView
{
    CharacterVisualChange::Condition base;  // +0x00  vptr, m_value, m_field08
    DWORD dwSlotKey;                        // +0x0C  character visual slot key
    DWORD dwLastState;                      // +0x10  last applied in-range result (avoids redundant work)
    WORD  wStart;                           // +0x14  game-time range start
    WORD  wEnd;                             // +0x16  game-time range end
    DWORD field18;                          // +0x18
    DWORD field1C;                          // +0x1C
};
C_ASSERT(sizeof(SConditionTimeView)                == 0x20);
C_ASSERT(offsetof(SConditionTimeView, dwSlotKey)   == 0x0C);
C_ASSERT(offsetof(SConditionTimeView, dwLastState) == 0x10);
