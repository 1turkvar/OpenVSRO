#include "SR_GameServer/GObjPC.h"

#include <new>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RecordT.h"
#include "SR_GameServer/AsyncQuery.h"
#include "SR_GameServer/PCClientConfig.h"
#include "SR_GameServer/CmdSrcNet.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjCOS_Pet.h"
#include "SR_GameServer/GObjPC_Exp.h"         // TrainingCamp_OnMemberChanged
#include "SR_GameServer/MsgStream.h"
#include "SR_GameServer/GObjPC_Calls.h"

// GObjPC_Transform.cpp: a player that takes the look of another object (m_Transform, +0x21A0;
// 0x3207 / 0x3208 to the region), the look a player gives (slot 333), a pet that becomes another
// reference object (sub_4EFD10) and the new model of a player's character (DB_Update_CHAR).

namespace
{

// The stream 0xCD3A80 (g_PCDataStream) as the game server's CMsgStream.
inline CMsgStream& PC_DataMsgStream()
{
    return static_cast<CMsgStream&>(g_PCDataStream);
}

// 0x3207: the game ID and, while the look is set, the look of the player to the region.
void PC_SendTransform(CGObjPC* pPC)
{
    CMsg* pMsg = GameMsg_Alloc(0x3207);
    pMsg->WriteBytes(&pPC->m_dwGameID, 4);
    CMsgStream& stream = PC_DataMsgStream();
    new (&stream) CMsgStream(pMsg);                     // sub_42C8F0
    if (pPC->m_Transform.pRefObj)
        PCTransform_Write(&g_PCDataStream, &pPC->m_Transform);
    stream.Detach(pMsg);
    GObj_SendToRegion(pPC, pMsg);
}

// Every field of the look back to 0.
inline void PCTransform_Clear(PC_TRANSFORM* pTransform)
{
    pTransform->fWalkSpeed = 0.0f;
    pTransform->pRefObj = NULL;
    pTransform->fRunSpeed = 0.0f;
    pTransform->bFixedSpeed = 0;
    pTransform->by05 = 0;
    for (int i = 0; i < 9; ++i)
        pTransform->adwItem[i] = 0;
}

// The type of the reference object (+0x80).
inline WORD Ref_GetTypeID(const void* pRef)
{
    return *(const WORD*)((const BYTE*)pRef + 0x80);
}

} // namespace

// 333 (0x4F0320): the look of this player for another one: the reference object, kind 2 (+04),
// the scale (+05) and the RefObjIDs of the inventory slots 0 .. 8.
int CGObjPC::vf333(DWORD dwArg1)
{
    PC_TRANSFORM* pTransform = (PC_TRANSFORM*)dwArg1;
    PCTransform_Clear(pTransform);
    CInstancePC* pRecord = static_cast<CInstancePC*>(m_pRecord);
    pTransform->pRefObj = (RefObjCommon*)pRecord->m_pRefObj;
    pTransform->bFixedSpeed = 2;
    pTransform->by05 = pRecord->Scale;
    for (int i = 0; i < 9; ++i)
    {
        CGItem* pItem = m_Inventory.GetItem(i);
        pTransform->adwItem[i] = pItem ? pItem->GetRefObjID() : 0;
    }
    // The original returns what the last write leaves in eax.
    return (int)pTransform->adwItem[8];
}

// sub_4F0040 (object in eax, player pushed; sub_593F50): the player takes the look of a player
// or a monster (its slot 333); 0 while he has a look or for another object.
BOOL GObjPC_TransformToObject(CGObjChar* pObj, CGObjPC* pPC)
{
    if (pPC->m_Transform.pRefObj || !pObj)
        return FALSE;
    if (!pObj->IsPC() && !pObj->IsMonster())
        return FALSE;
    pObj->vf333((DWORD)&pPC->m_Transform);
    PC_SendTransform(pPC);
    return TRUE;
}

// sub_4F00F0 (reference object in ecx, player in ebx; sub_593F50): the player takes the look of
// a character reference (TypeID 1-1 with bit 1): its walk / run speeds (+0xE4 / +0xE6) are
// fixed, the parameters 23 / 24 get the modifier 0.
void GObjPC_TransformToRef(const RefObjCommon* pRef, CGObjPC* pPC)
{
    if (!pRef)
        return;
    WORD wTypeID = Ref_GetTypeID(pRef);
    if (!(wTypeID & 2) || (wTypeID & 0x1C) != 4)
        return;
    PC_TRANSFORM& transform = pPC->m_Transform;
    PCTransform_Clear(&transform);
    transform.pRefObj = (RefObjCommon*)pRef;
    transform.bFixedSpeed = 1;
    transform.fWalkSpeed = (float)(int)*(const WORD*)((const BYTE*)pRef + 0xE4);
    transform.fRunSpeed = (float)(int)*(const WORD*)((const BYTE*)pRef + 0xE6);
    pPC->m_Param.Set(23, 3, 0, 0.0f);
    pPC->m_Param.Set(24, 3, 0, 0.0f);
    pPC->UpdateSpeed();
    PC_SendTransform(pPC);
}

// sub_4F0210 (__stdcall player; sub_5829D0): the look ends; a 1-1-2-1 look (with bit 1) gives the
// parameters 23 / 24 their modifier 100 back. 0x3208 to the region.
void __stdcall GObjPC_EndTransform(CGObjPC* pPC)
{
    PC_TRANSFORM& transform = pPC->m_Transform;
    if (!transform.pRefObj)
        return;
    WORD wTypeID = Ref_GetTypeID(transform.pRefObj);
    if ((wTypeID & 2) && (wTypeID & 0x1C) == 4 && (wTypeID & 0x60) == 0x40 &&
        (wTypeID & 0x780) == 0x80)
    {
        pPC->m_Param.Set(23, 3, 0, 100.0f);             // flt_B45E10
        pPC->m_Param.Set(24, 3, 0, 100.0f);
    }
    PCTransform_Clear(&transform);
    pPC->UpdateSpeed();
    CMsg* pMsg = GameMsg_Alloc(0x3208);
    GObj_SendToRegion(pPC, pMsg);
}

// sub_4EFD10 (pet in eax, reference object in ebx, owner pushed; sub_4D6210): the pet becomes
// another reference object of the same TypeID and +0x199: RefCharID, the level of the reference
// (+0x198), its HP / MP (+0x19C / +0x1A0), HGP 10000; the owner saves (slot 157, 8), the
// parameters and the skills of the pet start again, 0x30C9 kind 7 to the region. 5 when it does
// not change.
WORD GObjPC_MutateCOS(CGObjCOS* pCOS, const BYTE* pRefObj, CGObjChar* pOwner)
{
    if (!pCOS || !pRefObj)
        return 5;
    CInstanceCOS* pRecord = static_cast<CInstanceCOS*>(pCOS->m_pRecord);
    const BYTE* pCurRef = (const BYTE*)pRecord->m_pRefObj;
    if (pCurRef == pRefObj || Ref_GetTypeID(pRefObj) != Ref_GetTypeID(pCurRef) ||
        pCurRef[0x199] != pRefObj[0x199])
    {
        return 5;
    }
    pRecord->m_pRefObj = NULL;
    pRecord->SetColumn(&InstanceCOSData::RefCharID, *(const int*)(pRefObj + 8));   // sub_426540
    pRecord->ResolveRefObj();
    pRecord->SetColumn(&InstanceCOSData::Lvl, pRefObj[0x198]);                     // sub_44A7D0
    pRecord->SetColumn(&InstanceCOSData::HP, *(const int*)(pRefObj + 0x19C));      // sub_426510
    pRecord->SetColumn(&InstanceCOSData::MP, *(const int*)(pRefObj + 0x1A0));      // sub_4264E0
    pRecord->SetColumn(&InstanceCOSData::HGP, (short)10000);                       // sub_44A770
    pOwner->BackupData(8, (int)pCOS->m_dwGameID);
    pCOS->InitParams();
    SkillBlock_ResetForOwner(&pCOS->m_SkillBlock, pCOS);
    CmdSource_Slot16(pCOS->m_pCmdSource);
    CMsg* pMsg = GameMsg_Alloc(0x30C9);
    BYTE byKind = 7;
    pMsg->WriteBytes(&pCOS->m_dwGameID, 4);
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(pRefObj + 8, 4);
    GObj_SendToRegion(pCOS, pMsg);
    return 1;
}

// DB_Update_CHAR (0x4EFE50, RefObjID in ebx, player and scale pushed; CGItemExpendable::vf309):
// the character becomes another player model (TypeID 1-1-1 with bit 1) of the same race (+0x88);
// a model of the other gender (+0x199) needs the equipment (slots 0 .. 5 and 8) and the avatar
// inventory (0 .. 4) empty (0x1892). RefObjID and Scale go to the record and as an UPDATE to the
// database, the relations hear 0x40, the training camp the new model, then sub_4E0B50 (4). 2
// for a wrong model or a statement that does not fit (asserted).
WORD DB_Update_CHAR(DWORD dwRefObjID, CGObjPC* pPC, BYTE byScale)
{
    const BYTE* pRef = GameReferenceData_FindObj(GetSingleton_CGameReferenceData(), dwRefObjID);
    if (!pRef)
        return 2;
    WORD wTypeID = Ref_GetTypeID(pRef);
    if (!(wTypeID & 2) || (wTypeID & 0x1C) != 4 || (wTypeID & 0x60) != 0x20)
        return 2;
    CInstancePC* pRecord = static_cast<CInstancePC*>(pPC->m_pRecord);
    const BYTE* pCurRef = (const BYTE*)pRecord->m_pRefObj;
    if (pRef[0x88] != pCurRef[0x88])
        return 2;
    if (pCurRef[0x199] != pRef[0x199])
    {
        for (int i = 0; i < 6; ++i)
        {
            if (pPC->m_Inventory.GetItem(i))
                return 0x1892;
        }
        if (pPC->m_Inventory.GetItem(8))
            return 0x1892;
        for (int i = 0; i < 5; ++i)
        {
            if (pPC->m_AvatarInventory.GetItem(i))
                return 0x1892;
        }
    }
    const CDBTableInfo& info = CInstancePC::s_TableInfo;
    DBRecord_SetColumn(pRecord, info, pRecord->RefObjID, (int)dwRefObjID, 0);
    DBRecord_SetColumn(pRecord, info, pRecord->Scale, byScale, 0);
    pRecord->m_pRefObj = NULL;
    pRecord->ResolveRefObj();
    pRecord->m_qwDirty |= 0x20;
    char szQuery[0xC00];
    if (StringCchPrintfA(szQuery, 0xC00,
                         "UPDATE _CHAR SET REFOBJID = %d, SCALE = %d WHERE CHARID = %d",
                         dwRefObjID, byScale, (DWORD)pPC->GetID64()) != S_OK)
    {
        BSAssertFail();
        return 2;
    }
    AQ_BrutalQuery::Post(szQuery);
    pPC->NotifyRelations(0x40);
    if (pPC->m_pTrainingCamp)
        TrainingCamp_OnMemberChanged(pPC->m_pTrainingCamp, (DWORD)pPC->GetID64(), 7, dwRefObjID);
    GObjChar_4E0B50(pPC, 0, 1, 3, 1.0f, 4);
    return 1;
}
