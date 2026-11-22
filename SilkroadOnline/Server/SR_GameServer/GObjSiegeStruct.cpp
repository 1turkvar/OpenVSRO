#include "SR_GameServer/GObjSiegeStruct.h"

#include <stdlib.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/PoolObject.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GObjRelationMgr.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GItemEquip.h"
#include "SR_GameServer/GObjFactory.h"
#include "SR_GameServer/GObjPoolT.h"
#include "SR_GameServer/GParamKeeper.h"
#include "SR_GameServer/ParamKeeper.h"
#include "SR_GameServer/Guild.h"

#include "SR_GameServer/GObjSiegeObject.h"
#include "SR_GameServer/SiegeFortressMgr.h"

// The SQL statement buffer of slot 408 (StringCchPrintfA_wrap, 0xC00 characters).
static const int SIEGE_STRUCT_SQL_SIZE = 0xC00;

// The source file the CLAMP log of sub_4CFD50 names.
static const char* const GOBJ_SIEGE_STRUCT_SOURCE_FILE =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GObjSiegeStruct.cpp";

namespace
{

// ---------------------------------------------------------------------------------------------
// sub_4CEFE0: slot 346 of both siege classes


// A parameter taken from a DWORD column of the reference object (as an unsigned value).
struct SIEGE_REF_PARAM
{
    int     nParamID;
    DWORD   dwOffset;
};

// In the order of the original: MaxHP, MaxMP, PD, MD, HR, CHR, ER, BR, PAR, MAR.
const SIEGE_REF_PARAM s_aRefParam[] =
{
    { 3,  FIELD_OFFSET(RefObjChar, MaxHP) },
    { 4,  FIELD_OFFSET(RefObjChar, MaxMP) },
    { 5,  FIELD_OFFSET(RefObjChar, PD) },
    { 6,  FIELD_OFFSET(RefObjChar, MD) },
    { 11, FIELD_OFFSET(RefObjChar, HR) },
    { 12, FIELD_OFFSET(RefObjChar, CHR) },
    { 9,  FIELD_OFFSET(RefObjChar, ER) },
    { 10, FIELD_OFFSET(RefObjChar, BR) },
    { 7,  FIELD_OFFSET(RefObjChar, PAR) },
    { 8,  FIELD_OFFSET(RefObjChar, MAR) },
};

// Resists 0 .. 5 are parameters (after parameter 33); the order of the original.
const int s_anResistParam[6] = { 27, 28, 30, 29, 31, 32 };

// The resists that become source values of the skill block: index -> resist.
const int s_anResistSource[17] = { 6, 7, 8, 9, 10, 11, 13, 14, 15, 16, 19, 20, 17, 18, 21, 22, 24 };

inline float RefParam_ToFloat(const RefObjChar* pRef, DWORD dwOffset)
{
    return (float)*(const DWORD*)((const BYTE*)pRef + dwOffset);
}

}  // namespace

// sub_4CECA0
void InstanceSiegeFortressObject_SetHP(CInstanceSiegeFortressObject* pRecord, int nHP)
{
    pRecord->SetColumn(&InstanceSiegeFortressObjectData::HP, nHP);
}

CChunkAllocatorST<SiegeFortressStruct> SiegeFortressStruct::s_Pool(NULL, 0, 500,
                                                                   "SiegeFortressStruct");

CChunkAllocatorST<CGObjSiegeStruct> CGObjSiegeStruct::s_Pool(NULL, 0, 500, "CGObjSiegeStruct");

// ---------------------------------------------------------------------------------------------
// SiegeFortressStruct

// SiegeFortressStruct::vf00 (0x4CEDA0)
void SiegeFortressStruct::Release()
{
    PoolObject_Release(this, "SiegeFortressStruct");
}

// sub_4CED70
SiegeFortressStruct* SiegeFortressStruct_Alloc()
{
    return PoolObject_Alloc<SiegeFortressStruct>();
}

// sub_4CED80
void SiegeFortressStruct_Free(SiegeFortressStruct*& pStruct)
{
    PoolObject_FreePtr(pStruct);
}

// sub_4D17F0
void InstanceSiegeFortressStruct_SetState(CInstanceSiegeFortressStruct* pRecord, short nState)
{
    pRecord->SetColumn(&InstanceSiegeFortressStructData::State, nState);
}

void GObjSiege_LoadRefParams(CGObjNPC* pNPC, DWORD dwArg1)
{
    CParamKeeper* pParam = &pNPC->m_Param;
    ParamKeeper_SetEntry(0, pParam, 0, NULL, (float)pNPC->GetCharRecord()->GetLevel());

    // The speeds are 0 without a reference object; the other columns are read without a test.
    const RefObjChar* pRef = (const RefObjChar*)pNPC->m_pRecord->m_pRefObj;
    WORD wSpeed1 = 0;
    if (pRef)
        wSpeed1 = pRef->Speed1;
    ParamKeeper_SetEntry(23, pParam, 0, NULL, (float)wSpeed1);
    pRef = (const RefObjChar*)pNPC->m_pRecord->m_pRefObj;
    WORD wSpeed2 = 0;
    if (pRef)
        wSpeed2 = pRef->Speed2;
    ParamKeeper_SetEntry(24, pParam, 0, NULL, (float)wSpeed2);

    pRef = (const RefObjChar*)pNPC->m_pRecord->m_pRefObj;
    for (int i = 0; i < (int)_countof(s_aRefParam); ++i)
    {
        ParamKeeper_SetEntry(s_aRefParam[i].nParamID, pParam, 0, NULL,
                             RefParam_ToFloat(pRef, s_aRefParam[i].dwOffset));
    }
    ParamKeeper_SetEntry(33, pParam, 0, NULL, 15.0f);
    for (int i = 0; i < (int)_countof(s_anResistParam); ++i)
    {
        ParamKeeper_SetEntry(s_anResistParam[i], pParam, 0, NULL, (float)(DWORD)pRef->Resist[i]);
    }
    for (int i = 0; i < (int)_countof(s_anResistSource); ++i)
    {
        ParamBlock_AddSourceValue(i, (DWORD)pRef->Resist[s_anResistSource[i]], pNPC,
                                  (BYTE*)&pNPC->m_SkillBlock);
    }
    if (dwArg1 == 1)
        pParam->Update();
    ParamKeeper_SetEntry(140, pParam, 0, NULL, 100.0f);
}

// ---------------------------------------------------------------------------------------------
// CGObjSiegeStruct

BS_IMPLEMENT_RUNTIME_CLASS(CGObjSiegeStruct, NULL, NULL, &CGObjNPC::classCGObjNPC)

// sub_4CEDE0 (GObjFactory_NewObject, TypeID 1-2-5)
CGObj* GObjPool_New1_2_5()
{
    return GObjPool_New(CGObjSiegeStruct::s_Pool);
}

CGObjSiegeStruct::CGObjSiegeStruct()
{
    m_nPendingGold = 0;
    m_nSavedHP = 0;
}

// The release slot of CGObjNPC (slot 214 is not overridden), then the base.
CGObjSiegeStruct::~CGObjSiegeStruct()
{
    CGObjNPC::Release();
}

// CGObjSiegeStruct::vf54 (0x4CECD0)
int CGObjSiegeStruct::CanRepair()
{
    return (m_pRecord->m_pRefObj->Flags >> 6) & 1;
}

// CGObjSiegeStruct::vf55 (0x4CECF0)
int CGObjSiegeStruct::CanRevive()
{
    return (m_pRecord->m_pRefObj->Flags >> 7) & 1;
}

// CGObjSiegeStruct::vf213 (0x4CEE20)
void CGObjSiegeStruct::FreeToPool(CGObj** ppObj)
{
    GObjPool_Delete(s_Pool, ppObj, "CGObjSiegeStruct");
}

// CGObjSiegeStruct::vf212 (0x4CEF60). As CGObjSiegeObject: the default skills a second time.
BOOL CGObjSiegeStruct::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                                  DWORD dwArg4, DWORD dwArg5)
{
    if (!CGObjNPC::Initialize(dwWorldLayer, dwGameID, pRecord, dwArg4, dwArg5))
        return FALSE;
    if (!SkillBlock_LearnDefaultSkills(&m_SkillBlock, this))
        return FALSE;
    LoadRefParams(1);
    PostInitialize();
    m_nSavedHP = GetCurHP();
    return TRUE;
}

// CGObjSiegeStruct::vf294 (0x4CF540): the record, the RefEventStructID and the state, CGObjNPC's
// stream after the record, then for a type 5 structure the owner guild and its name.
void CGObjSiegeStruct::WriteToStream(CByteStream* pStream, int nMode)
{
    if (nMode != 2)
        BSAssertFail();
    m_pRecord->Write(pStream, nMode);
    WORD wState = GetState();
    DWORD dwRefEventStructID = GetRefEventStructID();
    pStream->Write<DWORD>(dwRefEventStructID);
    pStream->Write<WORD>(wState);
    WriteStateToStream(pStream, nMode);
    GObjSiege_WriteNPCPart(this, pStream);
    if (!IsSiegeStructType5())
        return;
    pStream->Write<DWORD>(GetOwnerGuildID());
    if (!GetOwnerGuildID())
        return;
    CGuildManager* pGuildMgr = GetSingleton_CGuildManager();
    CGuild* pGuild = pGuildMgr->FindGuild(GetOwnerGuildID());
    if (!pGuild)
        return;
    std::string strGuildName;
    Guild_GetName(pGuild, &strGuildName);
    pStream->WriteString(strGuildName.c_str());
}

// CGObjSiegeStruct::vf313 (0x4CFB60): structures of types 5 / 6 save only while alive.
BYTE CGObjSiegeStruct::SendVitalChange()
{
    BYTE bySent = CGObjChar::SendVitalChange();
    if (!bySent)
        return bySent;
    if (abs(m_nSavedHP - GetCurHP()) < 500)
        return bySent;
    if (!IsSiegeStructType6() && !IsSiegeStructType5())
    {
        DWORD dwRefEventStructID = GetRefEventStructID();
        DWORD dwFortressID = GetFortressID();
        GetSingleton_CSiegeFortressMgr()->SaveStruct(dwFortressID,
                                    dwRefEventStructID);
    }
    else
    {
        if (GetCurHP() <= 0)
            return bySent;
        CSiegeFortressMgr* pMgr = GetSingleton_CSiegeFortressMgr();
        DWORD dwRefEventStructID = GetRefEventStructID();
        pMgr->SaveStruct(GetFortressID(), dwRefEventStructID);
    }
    m_nSavedHP = GetCurHP();
    return bySent;
}

// sub_4CEFE0
void CGObjSiegeStruct::LoadRefParams(DWORD dwArg1)
{
    GObjSiege_LoadRefParams(this, dwArg1);
}

// CGObjSiegeStruct::vf370 (0x4CFFD0)
void CGObjSiegeStruct::ReleaseRelations()
{
    m_RelationMgr.Reset();
}

// CGObjSiegeStruct::vf400 (0x4CED10)
DWORD CGObjSiegeStruct::GetFortressID()
{
    return GetStructRecord()->FortressID;
}

// CGObjSiegeStruct::vf401 (0x4CED20)
DWORD CGObjSiegeStruct::GetOwnerGuildID()
{
    return GetStructRecord()->OwnerGuildID;
}

// CGObjSiegeStruct::vf402 (0x4CED30)
DWORD CGObjSiegeStruct::GetRefEventStructID()
{
    return GetStructRecord()->RefEventStructID;
}

// CGObjSiegeStruct::vf403 (0x4CED40)
DWORD CGObjSiegeStruct::GetRecordRefObjID()
{
    return GetStructRecord()->RefObjID;
}

// CGObjSiegeStruct::vf404 (0x4CF860). A forced change and the type 6 structures take the state
// as it is; type 5 only sends it; the others add bits (type 3 also clears them with 0 and resets
// its relations when the first bit comes). The State column is set inline (dirty group 3) on the
// first path and by sub_4D17F0 (InstanceSiegeFortressStruct_SetState) on the others.
BOOL CGObjSiegeStruct::SetState(WORD wState, BOOL bForce)
{
    if (bForce || IsSiegeStructType6())
    {
        GetStructRecord()->SetColumn(&InstanceSiegeFortressStructData::State, (short)wState);
        SendState();
        return TRUE;
    }
    if (IsSiegeStructType5())
    {
        SendState();
        return TRUE;
    }
    if (IsSiegeStructType3() && wState && !GetState())
        ReleaseRelations();
    if (wState && !(wState & GetState()))
    {
        WORD wNewState = (WORD)(GetState() | wState);
        InstanceSiegeFortressStruct_SetState(GetStructRecord(), (short)wNewState);
        SendState();
        return TRUE;
    }
    if (IsSiegeStructType3() && !wState && GetState())
    {
        InstanceSiegeFortressStruct_SetState(GetStructRecord(), 0);
        SendState();
        return TRUE;
    }
    return FALSE;
}

// CGObjSiegeStruct::vf405 (0x4CED50)
WORD CGObjSiegeStruct::GetState()
{
    return (WORD)GetStructRecord()->State;
}

// CGObjSiegeStruct::vf406 (0x4CED60)
TIMESTAMP_STRUCT* CGObjSiegeStruct::GetMakeDate()
{
    return &GetStructRecord()->MakeDate;
}

// CGObjSiegeStruct::vf407 (0x4CFFB0)
int CGObjSiegeStruct::GetRefExcept3()
{
    const RefObjChar* pRef = (const RefObjChar*)m_pRecord->m_pRefObj;
    if (!pRef)
    {
        BSAssertFail();
        return 0;
    }
    return pRef->Except[2].Value;
}

// CGObjSiegeStruct::vf408 (0x4CFC40)
BOOL CGObjSiegeStruct::BuildDeleteQuery(std::string* pstrQuery)
{
    char szQuery[SIEGE_STRUCT_SQL_SIZE];
    DWORD dwRefObjID = GetRefObjID();
    DWORD dwRefEventStructID = GetRefEventStructID();
    if (StringCchPrintfA(szQuery, SIEGE_STRUCT_SQL_SIZE,
                         "DELETE FROM _SiegeFortressStruct WHERE RefEventStructID=%d AND "
                         "RefObjID=%d", dwRefEventStructID, dwRefObjID))
    {
        BSAssertFail();
        return FALSE;
    }
    pstrQuery->assign(szQuery, strlen(szQuery));
    return TRUE;
}

// sub_4CFCE0 (the body of CGObjSiegeObject's slot 407)
int CGObjSiegeStruct::BuildUpdateQuery(std::string* pstrQuery)
{
    return m_pRecord->BuildUpdate(*pstrQuery, -1);
}

// CGObjSiegeStruct::vf410 (0x4CF9A0)
void CGObjSiegeStruct::SendState()
{
    CMsg* pMsg = GameMsg_Alloc(0x385F);
    WORD wState = GetState();
    DWORD dwRefEventStructID = GetRefEventStructID();
    DWORD dwFortressID = GetFortressID();
    BYTE byKind = 11;
    pMsg->Write<BYTE>(byKind);
    pMsg->Write<DWORD>(dwFortressID);
    pMsg->Write<DWORD>(m_dwGameID);
    pMsg->Write<DWORD>(dwRefEventStructID);
    pMsg->Write<WORD>(wState);
    if (IsSiegeStructType5())
    {
        CGuildManager* pGuildMgr = GetSingleton_CGuildManager();
        CGuild* pGuild = pGuildMgr->FindGuild(GetOwnerGuildID());
        if (pGuild)
        {
            std::string strGuildName;
            Guild_GetName(pGuild, &strGuildName);
            *pMsg << strGuildName.c_str();
        }
    }
    CGameWorldMgr* pWorldMgr = GetSingleton_CGameWorldMgr();
    GOBJ_POSITION pos;
    pWorldMgr->SendToWorldLayer(*(const DWORD*)GetWorldID(&pos), pMsg);
}

// ---------------------------------------------------------------------------------------------
// The helpers of the siege fortress part

// sub_4CFD00
BOOL GObjSiegeStruct_TakePendingGold(CGObjSiegeStruct* pStruct, CGObj* pChar)
{
    if (!pStruct->m_nPendingGold || !pChar)
        return FALSE;
    pChar->OffsetGold(-pStruct->m_nPendingGold, 0x28, 1, 0);
    pStruct->m_nPendingGold = 0;
    return TRUE;
}

// sub_4CFD50. The cost per HP is the repair cost of the reference object over the max HP,
// clamped to 1 .. 1e38; the gold may cover at most 4000000 HP. A structure at 0 HP counts as 1
// HP and gets one HP more (CLAMP to 1 .. max HP, line 419 of the original source).
DWORD GObjSiegeStruct_CalcRepair(CGObjSiegeStruct* pStruct, __int64 nGold, int* pnHP,
                                 WORD* pwError)
{
    if (nGold <= 0)
    {
        *pwError = 0x2830;
        return 0;
    }
    BOOL bWasDead = FALSE;
    int nCurHP = pStruct->GetCurHP();
    if (!nCurHP)
    {
        nCurHP = 1;
        bWasDead = TRUE;
    }
    int nMissing = pStruct->GetMaxHP() - nCurHP;
    if (nMissing <= 0)
    {
        *pnHP = 0;
        *pwError = 0x2831;
        return 0;
    }
    CInstanceObj* pRecord = pStruct->m_pRecord;
    if (!pRecord->m_pRefObj)
        BSAssertFail();
    float fCost = (float)(DWORD)pRecord->m_pRefObj->CostRepair;
    float fCostPerHP = (float)(fCost / (double)pStruct->GetMaxHP());
    if (fCostPerHP < 1.0f)
        fCostPerHP = 1.0f;
    else if (fCostPerHP >= 1.0e38f)
        fCostPerHP = 1.0e38f;

    __int64 nMaxHP = (__int64)((double)nGold / fCostPerHP);
    if (nMaxHP < 0)
        nMaxHP = 0;
    else if (nMaxHP >= 4000000)
        nMaxHP = 4000000;
    if ((__int64)nMissing > nMaxHP)
    {
        *pwError = 0x2830;
        return 0;
    }
    *pnHP = nMissing;
    DWORD dwCost = (DWORD)(__int64)(fCostPerHP * (double)nMissing);
    if (dwCost >= 100000000)
        dwCost = 100000000;
    if (bWasDead == TRUE)
    {
        if (nCurHP != 1)
            BSAssertFail();
        ++*pnHP;
        if (pStruct->GetMaxHP() < 1)
        {
            NetEngineLog(0x2000001,
                         "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d",
                         1.0, (double)pStruct->GetMaxHP(), GOBJ_SIEGE_STRUCT_SOURCE_FILE, 419);
            *pnHP = 1;
        }
        else if (*pnHP < 1)
        {
            *pnHP = 1;
            return dwCost;
        }
        if (*pnHP >= pStruct->GetMaxHP())
            *pnHP = pStruct->GetMaxHP();
    }
    return dwCost;
}
