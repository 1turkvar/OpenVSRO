#pragma once
#include <winsock2.h>
#include <windows.h>
#include <map>
#include <utility>
#include <vector>
#include <hash_set>
#include "SR_GameServer/ServiceCondition.h"
#include "ServerCommon/ShopApp.h"               // CShopAppGroup, CShopApp

class CGObjPC;
struct RefShopGroup;

// ---------------------------------------------------------------------------------------------
// CShopAppFactory (vftable 0xB02A08, 3 slots, 0x10 bytes): the shop groups of the game (one per
// _RefShopGroup row with an NPC, made by CGObjNPCNPC::InitShop) by the WORD group ID. The game
// server derives CGShopFactory (vftable 0xB02A40; the CSingletonT<CGShopFactory> step of its
// constructor sets g_pShopFactory 0xD6A9E4, GameExtern.h), whose slot 1 makes CGShopAppGroup
// objects. Chunk 79 declared the class (former item mall placeholder CSilkmall of g_pSilkmall
// with SILKMALL_VIEW); the constructor and the destructor come with chunks 94 / 108.

class CShopAppFactory
{
public:
    typedef std::map<DWORD, CShopAppGroup*> ShopAppGroupMap;

    // sub_616A00 (deleting slot 0 0x616B70, shared body): the vftable, ReleaseGroups, then the
    // map.
    virtual ~CShopAppFactory();                             // 0 Provided by chunk 94
    // CShopAppFactory::vf01 (0x616A60): a new CShopAppGroup (operator new 0x30, sub_616800),
    // NULL when operator new fails.
    virtual CShopAppGroup* CreateShopAppGroup();            // 1 Provided by chunk 108
    // CShopAppFactory::vf02 (0x616AC0, both classes): every group is deleted (its deleting
    // slot 1), then the map is emptied.
    virtual void ReleaseGroups();                                           // 2

    // sub_411B30 (factory in ebx; InitializeGame "Silkmall is successfully initialized"): a
    // group per _RefShopGroup row of the reference data (+0x170) whose RefNPCID is 0; the
    // build stops (after an assert) at the first group that cannot be made.
    void Build();                                                           // 0x411B30
    // sub_411BC0 (factory in eax): asserts when the group ID is there (and goes on); a new
    // group (slot 1) built from the row and its shops loaded, then it joins the map (an
    // existing ID keeps its group). NULL when slot 1 fails.
    CShopAppGroup* AddGroup(const RefShopGroup* pRef);                      // 0x411BC0
    // 0x411C60 (factory in ecx, ID in eax; the map find whose code CGameWorldMgr::FindWorld
    // shares): the group of the ID, NULL without one.
    CShopAppGroup* FindGroup(WORD wGroupID)
    {
        ShopAppGroupMap::iterator it = m_mapGroup.find(wGroupID);
        if (it == m_mapGroup.end())
            return NULL;
        return it->second;
    }
    // sub_619C10 (__thiscall, RefObjID pushed): the group whose NPC has the RefObjID
    // (CGShopAppGroup::GetNPCRefObjID), NULL without one or for 0.
    CShopAppGroup* FindGroupByNPC(DWORD dwRefObjID);                        // Provided by chunk 94
    // sub_523740 (group ID in ax, factory in ecx, index pushed; GObjPC_StorageManipulator.cpp):
    // the shop application of the group and the index, NULL without either.
    CShopApp* FindShopApp(WORD wGroupID, BYTE byIndex);                     // 0x523740

public:
    ShopAppGroupMap     m_mapGroup;     // +04 by the _RefShopGroup ID
};

C_ASSERT(sizeof(CShopAppFactory) == 0x10);

// CGShopFactory (vftable 0xB02A40; slot 0 0x619B90, slot 2 the base's).
class CGShopFactory : public CShopAppFactory
{
public:
    // CGShopFactory::vf01 (0x616D10): a new CGShopAppGroup (operator new 0x34), NULL when
    // operator new fails.
    virtual CShopAppGroup* CreateShopAppGroup();            // 1 Provided by chunk 108
};

C_ASSERT(sizeof(CGShopFactory) == 0x10);

// SCNothing (vftable 0xB02A50): no condition.
class SCNothing : public SCBase
{
public:
    // Slot 0 is the shared "return 1" (ReturnConst_1_4, 0x677A00).
    virtual BOOL IsValid(const SC_CONDITION_HEAD* /*pCond*/) { return TRUE; } // 0
    // SCNothing::vf01 (0x61BA30): 2 (mov ax, 2; the upper bits of eax are not set).
    virtual WORD Check(const SC_CONDITION_HEAD* pCond, CGObjPC** ppPC);     // 1
};

// sub_61B9F0 (set in eax, ID pushed; CGShop::SellItem): the ID is in the special item set
// (RefObjItem_GetSpecialItemIDSet, the quest / event items).
BOOL SpecialItemSet_Contains(const stdext::hash_set<int>& setID, int nID);
