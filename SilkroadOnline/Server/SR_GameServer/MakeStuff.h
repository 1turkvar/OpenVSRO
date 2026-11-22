#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "SR_GameServer/GObjPC.h"

// MakeStuff.h: the alchemy make-stuff objects of a player (the 0x7155 request; answer 0xB155).
// A request creates a temporary object of its kind, the object checks the inventory items of
// the request and stores them in the player's make-stuff block (CGObjPC +0x2210: vecOwned the
// new'd {slot, item, count} entries of the request, vec22 the rondo stacks of the inventory),
// then runs the first step at once; the player's tick (CGObjPC::vf415) creates the object again
// for each further step. The objects have no virtual destructor: they are freed with a plain
// operator delete (j__free).

class CGItem;
class CGObjPC;
class CMsg;
class RefObjItem;

// The make-stuff kinds of the 0x7155 request (PC_MAKESTUFF_STATE::by01).
enum
{
    MAKESTUFF_KIND_RESOLVE_MATERIAL = 1,    // CMakeStuff_ResolveMaterial
    MAKESTUFF_KIND_COMPOUND         = 2,    // CMakeStuff_Compound
};

// The results of the alchemy objects.
enum
{
    MAKESTUFF_ERR_ITEM              = 0x5806,   // no item / wrong kind / no rondo
    MAKESTUFF_ERR_RONDO             = 0x5807,   // too few rondos
    MAKESTUFF_ERR_INVENTORY_FULL    = 0x5808,
    MAKESTUFF_ERR_MATERIAL          = 0x5809,   // the compound misses a material
    MAKESTUFF_ERR_NO_COUNT          = 0x5810,   // a request with no item
    MAKESTUFF_ERR_INVALID_SLOT      = 0x5811,
    MAKESTUFF_ERR_ITEM_SET          = 0x5812,   // CMakeStuff_ResolveEquip: an item is set
    MAKESTUFF_ERR_MAGPARAM_NREP     = 0x5813,   // the equipment has the 'nrep' parameter
    MAKESTUFF_ERR_MAGPARAM_REP      = 0x5815,   // the equipment has the 'rep' parameter
    MAKESTUFF_ERR_AVATAR            = 0x5816,
    MAKESTUFF_ERR_DEVIL_SPIRIT      = 0x5817,
};

// The base of the make-stuff objects (no vftable of its own; 4 slots).
class CMakeStuff
{
public:
    explicit CMakeStuff(CGObjPC* pPC) : m_pPC(pPC) {}

    // Slot 0: an inventory item of the request (1 or an error).
    virtual WORD AddItem(CGItem* pItem, BYTE bySlot) = 0;
    // Slot 1: the step before the items are added (1 or an error).
    virtual WORD Prepare() = 0;
    // Slot 2: one step of the job (1 or an error).
    virtual WORD Execute() = 0;
    // Slot 3: the nIndex-th item of the request is accepted (1) or refused (2).
    virtual WORD CheckItem(CGItem* pItem, int nIndex, BYTE bySlot) = 0;

    // sub_509CD0 (object in eax; CMakeStuff_Compound slot 2): the inventory has an empty slot
    // (CGObjPC slot 138 with 0).
    BOOL HasEmptySlot();

    CGObjPC*    m_pPC;      // +04
};

// The _LogItem block of a resolved material (operation 0x8A; FillItemLog cases 138 / 139):
// the item is the DWORD block, the parameter the four names.
struct MAKESTUFF_RONDO_LOG
{
    DWORD       adwCount[4];        // +00 the material counts added
    DWORD       dwRefObjID;         // +10 the resolved item
    DWORD       dwRondo;            // +14 the rondos consumed
    std::string astrName[4];        // +18 the material code names (from character 25 on)
};

// CMakeStuff_ResolveMaterial (vftable 0xAF6B64, 0x94): a 3-3-11-4 material is resolved into
// the four materials of its Params[0 .. 3] (Desc the code name, Param the count per item) for
// rondos (ITEM_ETC_ARCHEMY_RONDO_01, 3-3-11-6): count * (price / 1000 + 1). One item per step.
class CMakeStuff_ResolveMaterial : public CMakeStuff
{
public:
    // sub_508490 (__stdcall)
    explicit CMakeStuff_ResolveMaterial(CGObjPC* pPC);

    WORD AddItem(CGItem* pItem, BYTE bySlot);                       // 0 0x508510
    WORD Prepare();                                                 // 1 0x5085D0
    WORD Execute();                                                 // 2 0x509030
    WORD CheckItem(CGItem* pItem, int nIndex, BYTE bySlot);         // 3 0x509290

    // sub_508750 (object in eax, item in ecx): the rondos needed for the item go to
    // *pdwNeeded; the rondo stacks hold at least as many.
    BOOL HasEnoughRondo(CGItem* pItem, DWORD* pdwNeeded);
    // sub_508800 (object in eax): every rondo stack with a count is still a rondo and they hold
    // at least dwNeeded.
    BOOL CheckRondo(DWORD dwNeeded);
    // sub_508950 (__thiscall on the item): the inventory has room for the four materials.
    BOOL HasRoomForMaterials(CGItem* pItem);
    // sub_508BB0 (__thiscall on the item): the four materials are added (fills m_Log), then the
    // item stack is deleted.
    BOOL AddMaterials(CGItem* pItem, DWORD dwSlot);
    // sub_508F20 (object in ebx): dwNeeded rondos are deleted, stack by stack.
    BOOL ConsumeRondo(DWORD dwNeeded);

    MAKESTUFF_RONDO_LOG m_Log;      // +08
    DWORD               m_dwCount;  // +90 the count of the item being resolved
};

// CMakeStuff_Compound (vftable 0xAF6B78, 8): a 3-3-11-3 recipe item and 3-3-11-5 materials make
// the item of the recipe's Params[4].Desc (one step).
class CMakeStuff_Compound : public CMakeStuff
{
public:
    explicit CMakeStuff_Compound(CGObjPC* pPC) : CMakeStuff(pPC) {}

    WORD AddItem(CGItem* pItem, BYTE bySlot);                       // 0 0x509320
    WORD Prepare();                                                 // 1 0x506380 (1)
    WORD Execute();                                                 // 2 0x509FA0
    WORD CheckItem(CGItem* pItem, int nIndex, BYTE bySlot);         // 3 0x50A0C0

    // sub_509450 (__stdcall): the recipe's four materials (Params[0 .. 3]) are among the items
    // of the request with at least the count each.
    BOOL CheckMaterials();
    // sub_5097B0 (object in eax): the materials (a test delete each, then the deletes) and
    // one recipe are deleted.
    BOOL ConsumeMaterials();
    // sub_509D00 (__stdcall): the result item is added (a random Params[1] byte for 3-3-11-1 /
    // 3-3-11-2 results), logged (0x88) and the materials consumed.
    BOOL CreateResult();
};
C_ASSERT(sizeof(CMakeStuff_Compound) == 8);

// The result of an equipment resolution (0xBC; ctor sub_50A5B0, dtor sub_50BFD0): two pairs of
// elements (index 0 .. 3 = earth / water / fire / wind) with their counts, up to two materials
// of each of two kinds with a parameter byte, the grade item of the alchemy merit.
struct ALCHEMY_RESOLVE_RESULT
{
    // sub_50A5B0 (__stdcall): adwElemB[0] stays unset (the original zeroes adwElemB[1] twice).
    ALCHEMY_RESOLVE_RESULT();

    DWORD       adwElemA[2];        // +00
    int         anCountA[2];        // +08
    DWORD       adwElemB[2];        // +10
    int         anCountB[2];        // +18
    int         nMatA;              // +20 at most 2 are added
    int         nMatB;              // +24
    std::string astrMatA[2];        // +28 3-3-11-2 items
    BYTE        abyMatA[2];         // +60
    std::string astrMatB[2];        // +64 3-3-11-1 / 3-3-11-7 items
    BYTE        abyMatB[2];         // +9C
    std::string strGradeItem;       // +A0
};

// CMakeStuff_ResolveEquip (vftable 0xAF6B8C, 0x74): an equipment is resolved into elements,
// materials and a grade item for rondos (ITEM_ETC_ARCHEMY_RONDO_02): price / 20000 + 1. The
// 0x7157 request (answer 0xB157) runs it at once.
class CMakeStuff_ResolveEquip : public CMakeStuff
{
public:
    // sub_50A680 (object in eax, player in ecx): nine {0xFF, 0, 0} entries.
    explicit CMakeStuff_ResolveEquip(CGObjPC* pPC);

    WORD AddItem(CGItem* pItem, BYTE bySlot);                       // 0 0x50A6F0
    WORD Prepare();                                                 // 1 0x50A740
    WORD Execute();                                                 // 2 0x50BE60
    WORD CheckItem(CGItem* pItem, int nIndex, BYTE bySlot);         // 3 0x50C070

    // sub_50A8C0 (object in eax): the equipment (an item 3-1) needs *pdwNeeded rondos; the
    // rondo stacks up to the first one that is no longer a rondo hold as many.
    BOOL HasEnoughRondo(DWORD* pdwNeeded);
    // sub_50AA50 (object in eax): CheckRondoStacks of the rondo 02.
    BOOL CheckRondo(DWORD dwNeeded);
    // sub_50ABA0 (__thiscall): a test add of the whole result counts the new stacks; the
    // inventory has as many empty slots.
    BOOL HasRoomForResult(ALCHEMY_RESOLVE_RESULT* pResult);
    // sub_50AFB0 (object in edi): nCount of the element item ITEM_ETC_ARCHEMY_ELEMENT_<element>
    // <degree> in full stacks, then the rest; each new stack (result 1) counts.
    BOOL AddElement(BYTE byElement, int nDegree, int nCount, int nTest, BYTE* pbyCount,
                    int nArg10);
    // sub_50B2C0 (count in edi, test in esi): one material item with its parameter byte.
    BOOL AddMaterial(BYTE* pbyCount, int nTest, std::string strCodeName, BYTE byParam,
                     int nArg10);
    // sub_50B3D0 (count in edi, test in esi): one grade item.
    BOOL AddGradeItem(BYTE* pbyCount, int nTest, std::string strCodeName, int nArg10);
    // sub_50B4E0 (__stdcall): the result of the equipment (random elements and counts from the
    // price, the plus, the degree and the magic parameter count).
    BOOL CalcResult(ALCHEMY_RESOLVE_RESULT* pResult);
    // sub_50BAF0 (__stdcall): the result is added.
    BOOL AddResult(ALCHEMY_RESOLVE_RESULT* pResult);
    // sub_50BD30 (object in edi): the rondos are deleted, then the equipment.
    BOOL ConsumeRondo(DWORD dwNeeded);

    PC_MAKESTUFF_ENTRY  m_aEntry[9];    // +08 entry 0 the equipment, the others unused
};

// sub_509BC0 (__stdcall; sub_509D00): a random nonzero byte of Params[1].Param of the reference
// item (0 without a reference).
BYTE MakeStuff_PickParamByte(const RefObjItem* pRef);

// sub_50AE10 (__cdecl; sub_50B4E0): a random nonzero byte of Params[1] / Params[2].Param of
// the reference item (0 without a reference or a byte).
BYTE MakeStuff_PickElementByte(const RefObjItem* pRef);

// sub_50A100 (player in ecx): the 0x7155 request: byte 2 starts a job of the kind that follows
// (unless one is active), anything else cancels (answer 0xB155 {1, 1}).
void GObjPC_OnMakeStuffReq(CGObjPC* pPC, CMsg* pMsg);
// sub_50A1B0 (__stdcall; sub_50A100): the request of the kind is checked, stored and its first
// step run.
void GObjPC_StartMakeStuff(CGObjPC* pPC, BYTE byKind, CMsg* pMsg);
// sub_50A460 (player in edi; CGObjPC::vf415): the next step of the stored job.
void GObjPC_ContinueMakeStuff(CGObjPC* pPC);
// sub_50C160 (__stdcall): the 0x7157 request: the equipment resolution (answer 0xB157 {1}).
void GObjPC_OnResolveEquipReq(CGObjPC* pPC, CMsg* pMsg);
