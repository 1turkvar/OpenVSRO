// NetProcessInObject.cpp (D:\vss-od\Silkroad\Client\client\NetProcessInObject.cpp): the CNetProcessIn handlers
// of the object spawns and the multi-message transfers collected in the chunk stream.
#include "CNetProcessIn.h"
#include "MsgStreamBuffer.h"
#include "CIGIDObject.h"
#include "CICharactor.h"
#include "CIItem.h"
#include "CDropItemManager.h"           // g_DropItemManager
#include "CGlobalDataManager.h"         // g_GlobalDataManager: the object records
#include "Data/SObjectDefinition.h"
#include "CICPlayer.h"                  // g_pLocalPlayer
#include "CICCos.h"                     // g_CICCosRuntimeClass
#include "CCOSDataMgr.h"
#include "CGEffSoundBody.h"             // g_pSoundBody
#include "CICUser.h"                    // g_CICUserRuntimeClass
#include "Data/CCharacterData.h"        // SCharacterRecord
#include "CISkillObj.h"                 // g_CISkillObjRuntimeClass
#include "TypeID.h"
#include "CGInterface.h"                // g_pCGInterface
#include "CGScript.h"                   // the quest scripts
#include "CGFXMainFrame.h"              // g_pMainFrame: the current process
#include "CProcess.h"
#include "CGame.h"                      // g_Game: the media pack
#include "BSLib/BSDebug.h"              // BSDebugOutput / BSAssertDialog
#include <string.h>                     // _strlwr_s

// --- unported callees ---
// 0x6CC470 (CIFStorageRoom, index SetGold): the storage window's gold.
extern void (__thiscall* CIFStorageRoom_SetGold)(CIFWnd* pStorage, __int64 nGold);              // 0x6CC470
// 0x8A8C20 (free, index HandleStorageItemList): read the collected storage items.
extern void (__stdcall* HandleStorageItemList)(CMsgStreamBuffer* pMsg);                         // 0x8A8C20
// 0x885550 (free, index ApplyGuildInfoBlock): read the collected guild information.
extern void (__stdcall* ApplyGuildInfoBlock)(CMsgStreamBuffer* pMsg);                           // 0x885550
// The skill decoration factory (data-section function pointer) and the skill action starter on it.
extern CIEntity* (__cdecl* g_pfnCreateSkillDeco)();                                             // 0x110A820
extern void (__thiscall* StartSkillActionById)(CIEntity* pDeco, DWORD dwToken, CICharactor* pChar,
                                               DWORD dwEffectId, int nArg3, int nArg4, int nArg5); // 0xA54020
// 0x8113D0 (CIFCOSManager, index RelayFlagToActiveCOSControl): hand bFlag to the active COS control.
extern void (__thiscall* CIFCOSManager_RelayFlagToActiveCOSControl)(CIFWnd* pManager, int bFlag); // 0x8113D0
class CIFMainPopup;                     // unported
class CIFInventory;                     // unported
// 0x6A1D20 (CIFMainPopup): the inventory panel of the main popup.
extern CIFInventory*  (__thiscall* CIFMainPopup_GetInventory)(CIFMainPopup* pPopup);            // 0x6A1D20
// 0x6B7020 / 0x6CE720 (CIFInventory / CIFStorageRoom, index SetSlotCount): the usable slot count.
extern void (__thiscall* CIFInventory_SetSlotCount)(CIFInventory* pInventory, int nSlots);      // 0x6B7020
extern void (__thiscall* CIFStorageRoom_SetSlotCount)(CIFWnd* pStorage, int nSlots);            // 0x6CE720
// 0x674B00 (free, index ResetAllSlotAlpha): every slot of the interface opaque again.
extern void  (__cdecl* ResetAllSlotAlpha)();                                                     // 0x674B00
// 0x8AB0E0 ("OnMyCharacterEntered"): read the collected own character's data and enter the world.
extern void (__stdcall* OnMyCharacterEntered)(CMsgStreamBuffer* pMsg);                          // 0x8AB0E0

namespace
{
    const char  kSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NetProcessInObject.cpp";

    const DWORD REFOBJ_SKILL_OBJECT = 0xFFFFFFFF;   // SpawnObject: a skill object (type word follows)
    const DWORD REFOBJ_NONE         = 0xFFFFFFFE;   //              no object of its own (DWORD + type)
    const WORD  MSG_OBJECT_LIST     = 0x3019;       // the message id of a group spawn stream
    const WORD  OBJECT_LIST_SERVER  = 0;            // the one list key the handlers use
    const BYTE  OBJECT_LIST_SPAWN   = 1;            // ProcessObjectList kinds
    const BYTE  OBJECT_LIST_DESPAWN = 2;
    const UINT  CONTROL_STORAGE     = 19;           // CGInterface panel: CIFStorageRoom
    const DWORD kSystemMessageColor = 0xFFDBC99B;
    const BYTE  SLOT_COUNT_INVENTORY = 1;           // OnSlotCount kinds
    const BYTE  SLOT_COUNT_STORAGE   = 2;
    const int   EQUIPMENT_SLOT_COUNT = 13;          // the inventory count includes the equipment slots
    const DWORD SKILL_LEVEL_UP_COS  = 0x80000022;   // the level-up effects (system skills)
    const DWORD SKILL_LEVEL_UP      = 0x80000006;
    const DWORD EFFECT_SELECTED_BLESS = 0x80000020;   // OnSelectedObjectEffect
    const BYTE  STATE_TURN          = 10;           // CICharactor::TryEnterState
    const BYTE  STATE_ACTION_USER   = 13;
    const BYTE  STATE_ACTION        = 7;
    const BYTE  RIDE_STATE_OFF      = 0;            // OnRideStateResult
    const BYTE  RIDE_STATE_ON       = 1;
    const WORD  ERROR_RETRY_TARGET  = 0x1C0E;       // OnTargetRequestError: send the request again
    const WORD  MSG_TARGET_REQUEST  = 0x703C;
    const double kByteAngleUnits    = 255.0;        // the 8-bit heading of 0x3036
    const double kDegreesPerCircle  = 360.0;
    const double kDegreesToRadians  = 0.01745329238474369;

    // 0xD879D0 (EUC-KR): "***** Big trouble. Told to destroy My Player."
    const char kDespawnOwnPlayer[] =
        "***** \xC5\xAB\xC0\xCF\xB3\xB5\xB4\xD9. My Player\xB8\xA6 \xBC\xD2\xB8\xEA\xC7\xCF\xB6\xF3\xB0\xED "
        "\xBF\xD4\xB4\xD9.";
}

// 0x8ABF60
CMsgStreamBuffer* CNetProcessIn::FindObjList(WORD wServer)
{
    for ( LList<SNetObjectList>::Type::iterator it = m_lstObjectLists.begin(); it != m_lstObjectLists.end(); ++it )
    {
        if ( it->wServer == wServer )
            return it->pStream;
    }
    return NULL;
}

// 0x8ABFA0
CMsgStreamBuffer* CNetProcessIn::CreateObjList(WORD wServer)
{
    if ( FindObjList(wServer) && !BSAssertDialog(1895, kSourceFile, "FindObjList(wSvr) == NULL (%d)", wServer) )
        __debugbreak();
    SNetObjectList list;
    list.wServer = wServer;
    list.wPad02 = 0;
    list.pStream = new CMsgStreamBuffer(MSG_OBJECT_LIST);
    m_lstObjectLists.push_back(list);
    return list.pStream;
}

// 0x8AC340
void CNetProcessIn::RemoveObjList(WORD wServer)
{
    for ( LList<SNetObjectList>::Type::iterator it = m_lstObjectLists.begin(); it != m_lstObjectLists.end(); ++it )
    {
        if ( it->wServer == wServer )
        {
            delete it->pStream;
            m_lstObjectLists.erase(it);
            return;
        }
    }
    if ( !BSAssertDialog(1917, kSourceFile, "0") )
        __debugbreak();
}

// 0x8AC070
void CNetProcessIn::ClearObjectLists()
{
    for ( LList<SNetObjectList>::Type::iterator it = m_lstObjectLists.begin(); it != m_lstObjectLists.end(); ++it )
    {
        CMsgStreamBuffer* pStream = it->pStream;
        pStream->m_nRead = pStream->m_nWritten;     // no "not fully read" assert from the destructor
        delete pStream;
    }
    m_lstObjectLists.clear();
}

// 0x8A6D20
void CNetProcessIn::ProcessObjectList(CMsgStreamBuffer* pList)
{
    BYTE byKind = 0;
    *pList >> byKind;
    switch ( byKind )
    {
    case OBJECT_LIST_SPAWN:
    {
        WORD wCount = 0;
        *pList >> wCount;
        for ( ; wCount; --wCount )
            SpawnObject(pList, FALSE);
        break;
    }
    case OBJECT_LIST_DESPAWN:
    {
        WORD wCount = 0;
        *pList >> wCount;
        for ( ; wCount; --wCount )
            OnObjectDespawn(pList);
        break;
    }
    case 0:
        if ( !BSAssertDialog(1116, kSourceFile, "byListSub") )
            __debugbreak();
        break;
    }
}

// 0x8A6BD0
void CNetProcessIn::SpawnObject(CMsgStreamBuffer* pMsg, int bSingle)
{
    DWORD dwRefObjId = 0;
    *pMsg >> dwRefObjId;
    CIGIDObject* pObject;
    if ( dwRefObjId == REFOBJ_SKILL_OBJECT )
    {
        WORD wType = 0;
        *pMsg >> wType;
        const STypeID type(wType);
        if ( type.GetTID1() != 5 || type.GetTID2() != 2 )
        {
            // BUG(CL-1926): the original goes on with the bSingle flag as the object pointer.
            return;
        }
        pObject = CIGIDObject::CreateGidObjectOfClass(&g_CISkillObjRuntimeClass, REFOBJ_SKILL_OBJECT);
    }
    else if ( dwRefObjId == REFOBJ_NONE )
    {
        DWORD dwUnused = 0;
        WORD wType = 0;
        *pMsg >> dwUnused;
        *pMsg >> wType;
        // BUG(CL-1926): as above, the original goes on with the bSingle flag as the object pointer.
        return;
    }
    else
    {
        pObject = CIGIDObject::CreateIGIDObjectByType(dwRefObjId);
    }
    if ( !bSingle )
        pObject->m_bSpawnedNew = 1;
    pObject->ReadSpawnData(pMsg);
    if ( bSingle )
        pObject->ReadSpawnType(pMsg);
}

// 0x8AB590
BOOL CNetProcessIn::LoadQuestScript(const LString& strName)
{
    if ( strName.empty() )
        return FALSE;
    CGScript::DestroyAllScripts();
    const RECT rcEmpty = { 0, 0, 0, 0 };
    CGScript* pScript = static_cast<CGScript*>(
        CGWnd::CreateWnd(g_pMainFrame->m_pProcess, &g_CGScriptRuntimeClass, &rcEmpty, 0, 0));
    LString strPath = LString("script\\q_script\\") + strName + ".txt";
    _strlwr_s(&strPath[0], strPath.size() + 1);
    return pScript->ExecuteScriptFile(strPath, g_Game.m_pMediaFM) ? TRUE : FALSE;
}

// 0x87FCD0
void CNetProcessIn::OnGuildInfoBegin(CMsgStreamBuffer* /*pMsg*/)
{
    m_pChunkStream->ResetCursors();
    m_pChunkStream->BeginWrite();
}

// 0x887300
void CNetProcessIn::OnGuildInfoEnd(CMsgStreamBuffer* /*pMsg*/)
{
    m_pChunkStream->BeginRead();
    ApplyGuildInfoBlock(m_pChunkStream);
}

// 0x8A6580
void CNetProcessIn::OnCharacterDataBegin(CMsgStreamBuffer* /*pMsg*/)
{
    m_pChunkStream->ResetCursors();
    m_pChunkStream->BeginWrite();
}

// 0x8A6CA0
void CNetProcessIn::OnObjectSpawn(CMsgStreamBuffer* pMsg)
{
    SpawnObject(pMsg, TRUE);
}

// 0x8A6CC0
void CNetProcessIn::OnObjectDespawn(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    *pMsg >> dwGID;
    if ( g_pLocalPlayer && g_pLocalPlayer->m_dwGID == dwGID )
        BSDebugOutput(kDespawnOwnPlayer);
    CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 1087)->Despawn(0);
}

// 0x8A74F0
void CNetProcessIn::OnStorageBegin(CMsgStreamBuffer* pMsg)
{
    m_pChunkStream->ResetCursors();
    m_pChunkStream->BeginWrite();
    __int64 nGold = 0;
    *pMsg >> nGold;
    CIFStorageRoom_SetGold(g_pCGInterface->m_windows.FindValueByKey(CONTROL_STORAGE, true), nGold);
}

// 0x8A7870
void CNetProcessIn::OnNpcRecordsEnd(CMsgStreamBuffer* /*pMsg*/)
{
    BYTE byCount = 0;
    *m_pChunkStream >> byCount;
    for ( ; byCount; --byCount )
    {
        // 0x8A7820 (inline): a record of three DWORDs and a byte (all dropped); each one sends the NPC
        // close request.
        DWORD dwValue = 0;
        BYTE  byValue = 0;
        *m_pChunkStream >> dwValue;
        *m_pChunkStream >> dwValue;
        *m_pChunkStream >> dwValue;
        *m_pChunkStream >> byValue;
        g_pCGInterface->SendNpcCloseRequest();
    }
}

// 0x8A8C00 / 0x8A8C10 / 0x8A9000 / 0x883060
void CNetProcessIn::OnAppendChunk(CMsgStreamBuffer* pMsg)
{
    m_pChunkStream->AppendRemaining(pMsg);
}

// 0x8A8FC0
void CNetProcessIn::OnNpcRecordsBegin(CMsgStreamBuffer* pMsg)
{
    BYTE byFlag = 0;
    *pMsg >> byFlag;
    if ( byFlag )
    {
        m_pChunkStream->ResetCursors();
        m_pChunkStream->WriteBytes(&byFlag, sizeof(byFlag));
    }
}

// 0x8A9100
void CNetProcessIn::OnStorageEnd(CMsgStreamBuffer* /*pMsg*/)
{
    m_pChunkStream->BeginRead();
    HandleStorageItemList(m_pChunkStream);
}

// 0x8ABBA0
void CNetProcessIn::OnCharacterDataEnd(CMsgStreamBuffer* /*pMsg*/)
{
    m_pChunkStream->BeginRead();
    OnMyCharacterEntered(m_pChunkStream);
}

// 0x8ABCC0
void CNetProcessIn::OnQuestScript(CMsgStreamBuffer* pMsg)
{
    LString strName;
    DWORD dwValue = 0;
    *pMsg >> strName;
    *pMsg >> dwValue;
    LoadQuestScript(strName);
}

// 0x8AC0E0
void CNetProcessIn::OnGroupSpawnBegin(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    WORD wCount = 0;
    *pMsg >> byKind;
    *pMsg >> wCount;
    if ( !byKind && !BSAssertDialog(1969, kSourceFile, "byListSub") )
        __debugbreak();
    CMsgStreamBuffer* pList = CreateObjList(OBJECT_LIST_SERVER);
    pList->BeginWrite();
    pList->WriteBytes(&byKind, sizeof(byKind));
    pList->WriteBytes(&wCount, sizeof(wCount));
}

// 0x8AC170
void CNetProcessIn::OnGroupSpawnData(CMsgStreamBuffer* pMsg)
{
    FindObjList(OBJECT_LIST_SERVER)->AppendRemaining(pMsg);
}

// 0x8AC3D0
void CNetProcessIn::OnGroupSpawnEnd(CMsgStreamBuffer* /*pMsg*/)
{
    CMsgStreamBuffer* pList = FindObjList(OBJECT_LIST_SERVER);
    pList->BeginRead();
    pList->m_wMsgID = MSG_OBJECT_LIST;
    ProcessObjectList(pList);
    RemoveObjList(OBJECT_LIST_SERVER);
}

// 0x8A75C0 [0x304D]
void CNetProcessIn::OnItemOwnerReleased(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    *pMsg >> dwGID;
    CIItem* pItem = static_cast<CIItem*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 2649));
    pItem->m_dwOwnerId = 0;
    pItem->m_bHasOwner = 0;
    // The drop is listed again without an owner, with the decay time of its record.
    const SObjectDefinition* pRecord = g_GlobalDataManager.FindObjectRecordById(pItem->m_dwRefObjId);
    SDropSpawnPos place;
    place.reserved00 = pItem->m_dwUnknown74;
    place.reserved04 = pItem->m_dwUnknown78;
    place.wRegionID  = pItem->m_wRegionId;
    place.reserved0A = pItem->m_wPad7E;
    place.fPosX      = pItem->m_vLocalPos.x;
    place.fPosY      = pItem->m_vLocalPos.y;
    place.fPosZ      = pItem->m_vLocalPos.z;
    g_DropItemManager.AddItem(dwGID, (int)pRecord->dwDecayTime, &place, pRecord->wTypeBits, 0);
}

// 0x8A7630 [0x30DF]
void CNetProcessIn::OnHwanMode(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byMode = 0;
    *pMsg >> dwGID;
    *pMsg >> byMode;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 2685));
    if ( pCharactor )
        pCharactor->SetHwanMode(byMode);
}

// 0x8A7A20 [0xB0A7]
void CNetProcessIn::OnResultError26(CMsgStreamBuffer* pMsg)
{
    ShowResultError(pMsg, 26);
}

// 0x8A7A70 [0xB0C6]
void CNetProcessIn::OnResultError12(CMsgStreamBuffer* pMsg)
{
    ShowResultError(pMsg, 12);
}

// 0x8A7AC0 [0xB0C7]
void CNetProcessIn::OnSlotAlphaResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    ResetAllSlotAlpha();
    if ( byResult == 1 )
    {
        BYTE byValue = 0;
        *pMsg >> byValue;
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(12, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8A7B30 [0xB116]
void CNetProcessIn::OnResultError12Only2(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(12, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8A7020 [0x3054]
void CNetProcessIn::OnLevelUpEffect(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    *pMsg >> dwGID;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwGID));
    if ( !pCharactor )
        return;
    CIEntity* pDeco = g_pfnCreateSkillDeco();
    bool bOwn;
    if ( pCharactor->IsExactKindOf(&g_CICCosRuntimeClass) )
    {
        StartSkillActionById(pDeco, 0, pCharactor, SKILL_LEVEL_UP_COS, 0, 1, 0);
        bOwn = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwGID) != NULL;
    }
    else
    {
        StartSkillActionById(pDeco, 0, pCharactor, SKILL_LEVEL_UP, 0, 1, 0);
        bOwn = CICPlayer::IsLocalPlayer(pCharactor);
    }
    if ( bOwn )
        g_pSoundBody->PlayDispatchedSound(L"snd_levup", pCharactor, 0);
    pCharactor->AddAttachedEntity(pDeco);
}

// 0x8A7690 [0x30CA]
void CNetProcessIn::OnObjectKindAndPk(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byFlags = 0;
    *pMsg >> dwGID;
    *pMsg >> byFlags;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwGID));
    if ( byFlags & 1 )
    {
        BYTE byKind = 0;
        *pMsg >> byKind;
        pCharactor->SetObjectKind(byKind);
    }
    if ( byFlags & 2 )
    {
        BYTE byPkState = 0;
        *pMsg >> byPkState;
        pCharactor->SetPkState(byPkState);
    }
}

// 0x8A7720 [0xB0CB]
void CNetProcessIn::OnRideStateResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwGID = 0;
        BYTE  byState = 0;
        DWORD dwValue = 0;
        *pMsg >> dwGID;
        *pMsg >> byState;
        *pMsg >> dwValue;
        CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwGID));
        pCharactor->SetRideState(byState);
        if ( byState == RIDE_STATE_OFF )
        {
            pCharactor->DetachRide();
        }
        else if ( byState == RIDE_STATE_ON )
        {
            pCharactor->m_dwUnknown2A4 = dwValue;
            pCharactor->PlayAnimation(0, 0, 0, 0, 1.0f, 1.0f);
        }
        CIFCOSManager_RelayFlagToActiveCOSControl(g_pCGInterface->GetCosManagerWnd(), 1);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(14, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8A78B0 [0x3036]
void CNetProcessIn::OnObjectHeadingByte(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byAngle = 0;
    *pMsg >> dwGID;
    *pMsg >> byAngle;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwGID));
    if ( !pCharactor || pCharactor->GetRideObject() )
        return;
    const float fRadians = (float)((double)byAngle / kByteAngleUnits * kDegreesPerCircle * kDegreesToRadians);
    pCharactor->SetAngle(CIGIDObject::NormalizeAnglePlusHalfPi(fRadians));
    pCharactor->TryEnterState(STATE_TURN, 0);
}

// 0x8A7950 [0x3091]
void CNetProcessIn::OnObjectActionState(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byParam = 0;
    *pMsg >> dwGID;
    *pMsg >> byParam;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 3058));
    if ( pCharactor->IsKindOf(&g_CICUserRuntimeClass) )
    {
        pCharactor->TryEnterState(STATE_ACTION_USER, byParam);
        return;
    }
    if ( !pCharactor->IsKindOf(&g_CICCosRuntimeClass) )
    {
        pCharactor->TryEnterState(STATE_ACTION, byParam);
        return;
    }
    // A COS of TypeID4 3 / 4 takes the user state for parameter 1.
    const SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(pCharactor->m_dwRefObjId);
    if ( byParam == 1 && STypeID(pRecord->wTypeBits).IsTypeId_1_2_3_Tier34() )
        pCharactor->TryEnterState(STATE_ACTION_USER, 0);
    else
        pCharactor->TryEnterState(STATE_ACTION, byParam);
}

// 0x8A7EE0 [0x30DC]
void CNetProcessIn::OnSelectedObjectEffect(CMsgStreamBuffer* pMsg)
{
    DWORD dwValue = 0;
    BYTE  byFlag = 0;
    *pMsg >> dwValue;
    *pMsg >> byFlag;
    if ( byFlag != 1 )
        return;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(g_pCGInterface->GetSelectedObjectId());
    if ( pObject && pObject->IsKindOf(&g_CICharactorRuntimeClass) )
        static_cast<CICharactor*>(pObject)->SetAttachedEffect(EFFECT_SELECTED_BLESS);
}

// 0x8A8EA0 [0xB03C]
void CNetProcessIn::OnTargetRequestError(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != 2 )
        return;
    WORD wError = 0;
    *pMsg >> wError;
    if ( wError != ERROR_RETRY_TARGET || !BeginNetRequest(MSG_TARGET_REQUEST, FALSE) )
        return;
    CMsgStreamBuffer msgRequest(MSG_TARGET_REQUEST);
    msgRequest.BeginWrite();
    const DWORD dwTarget = g_pCGInterface->GetSelectedObjectId();
    const BYTE  byOne = 1;
    msgRequest.WriteBytes(&dwTarget, sizeof(dwTarget));
    msgRequest.WriteBytes(&byOne, sizeof(byOne));
    msgRequest.BeginRead();
    SendNetMessage(&msgRequest);
}

// 0x8A7550 [0x3092]
void CNetProcessIn::OnSlotCount(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    BYTE byCount = 0;
    *pMsg >> byKind;
    *pMsg >> byCount;
    if ( byKind == SLOT_COUNT_INVENTORY )
        CIFInventory_SetSlotCount(CIFMainPopup_GetInventory(g_pCGInterface->GetMainPopup()),
                                  byCount - EQUIPMENT_SLOT_COUNT);
    else if ( byKind == SLOT_COUNT_STORAGE )
        CIFStorageRoom_SetSlotCount(g_pCGInterface->m_windows.FindValueByKey(CONTROL_STORAGE, true), byCount);
}
