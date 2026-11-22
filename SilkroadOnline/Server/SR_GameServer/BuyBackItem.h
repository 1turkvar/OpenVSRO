#pragma once
#include <winsock2.h>
#include <windows.h>
#include <vector>
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/GObj.h"
#include <set>
#include "SR_GameServer/GObjRelationMgr.h"

// An item a player sold to an NPC (0xE8 bytes): the item record, the price it can be bought
// back for and the value the storage update carries.
struct CBuyBackItem : public CInstanceItem
{
    // sub_42A3F0: InitData of the record, the price 0 (the value stays as it is).
    CBuyBackItem();

    __int64     m_nPrice;       // +D8
    __int64     m_nValue;       // +E0
};

C_ASSERT(FIELD_OFFSET(CBuyBackItem, m_nPrice) == 0xD8);

C_ASSERT(FIELD_OFFSET(CBuyBackItem, m_nValue) == 0xE0);

C_ASSERT(sizeof(CBuyBackItem) == 0xE8);

// The base of the observers (vftable 0xAE0BE0; CGObjRelation derives from it).
class CObserver
{
public:
    // Inlined in CGObjRelation::ctor (0x432ca0).
    CObserver()
    {
        m_pOwner = NULL;
        m_pPublisher = NULL;
    }
    // CObserver::scalar_deleting_dtor (0x432940): stores the vtable only (no detach).
    virtual ~CObserver() {}                                                 // 0
    // CObserver::vf01 (0x429F50): leaves the publisher it observes; the argument is not used.
    virtual void Detach(DWORD dwArg);                                       // 1
    // Slot 2 (pure): the publisher's character notifies the observer.
    virtual void OnNotify(CGObjChar* pSource, DWORD dwFlags) = 0;           // 2

public:
    CGObjChar*      m_pOwner;       // +04 the character the observer belongs to
    CPublisher*     m_pPublisher;   // +08
};

C_ASSERT(FIELD_OFFSET(CObserver, m_pOwner) == 0x04);

C_ASSERT(FIELD_OFFSET(CObserver, m_pPublisher) == 0x08);
