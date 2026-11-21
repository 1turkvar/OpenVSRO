#include "GameServer/AITactics.h"

#include <stdlib.h>
#include <string.h>
#include <map>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/RefDataObj.h"            // RefObjChar
#include "ServerCommon/ReferenceData.h"         // RefTacticsRow, RefNestRow, RefObjCharExtraSkill
#include "GameServer/GameAI.h"
#include "GameServer/GameExtern.h"              // GetSingleton_CGameAI
#include "GameServer/GameServerExtern.h"        // GetSingleton_CGameReferenceData
#include "GameServer/GameWorldExtern.h"         // GObj_Place
#include "GameServer/GCharAutoCommandActor.h"   // SkillBlock_GetUsableSkill
#include "GameServer/GObjChar.h"

// ---------------------------------------------------------------------------------------------
// Provided by the skill part (CSkillData) and GS104 (the reference tactics).

namespace
{

inline DWORD SkillData_GetID(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x04);
}
inline WORD SkillData_GetRange(const CSkillData* pSkill)
{
    return *(const WORD*)((const BYTE*)pSkill + 0x92);
}
// The masks of the monster types (+4BC) and classes (+4C0) that may use the skill, NULL for
// every one.
inline const DWORD* SkillData_GetTypeMask(const CSkillData* pSkill)
{
    return *(const DWORD* const*)((const BYTE*)pSkill + 0x4BC);
}
inline const DWORD* SkillData_GetClassMask(const CSkillData* pSkill)
{
    return *(const DWORD* const*)((const BYTE*)pSkill + 0x4C0);
}

// The extra skills of the reference objects (CGameReferenceData +AB0, by RefObjID; the key is
// compared unsigned).
typedef std::map<DWORD, RefObjCharExtraSkill*> GameRefExtraSkillMap;

inline GameRefExtraSkillMap& GameReferenceData_GetExtraSkillMap(CGameReferenceData* pRef)
{
    return *(GameRefExtraSkillMap*)((BYTE*)pRef + 0xAB0);
}

} // namespace

// sub_6AB1D0 (tactics in eax, skill ID pushed): the _RefAISkill row of the skill in the map +B0
// of the tactics, NULL without one. Provided by GS104.
const RefAISkill* RefTactics_FindAISkill(RefTacticsRow* pRef, DWORD dwSkillID);

// The bits of the monster types (0xC64060, index GetMonsterType) and of the monster classes
// (0xC64068, index GetMonsterClass) a skill's masks are tested with. They are one table in the
// original: a type above 1 reads the class bits.
const DWORD g_adwAISkillUserBit[11] = { 1, 2, 1, 2, 4, 8, 16, 32, 64, 128, 256 };

// ---------------------------------------------------------------------------------------------
// AI::CAIMsg

void* AI::CAIMsg::Read(void* pDest, WORD wSize)
{
    int nEnd = m_nReadPos + wSize;
    if (nEnd > m_nSize)
        throw (int)0;
    if (!m_bReading)
        return memset(pDest, 0, wSize);
    void* pResult = memcpy(pDest, m_abData + m_nReadPos, wSize);
    m_nReadPos = nEnd;
    return pResult;
}

// ---------------------------------------------------------------------------------------------
// AI::CTactics

AI::CTactics::CTactics()
{
    m_pSquad = NULL;
    m_dwSquadSlot = 0;
    m_dwB0 = 0;
    m_dwB4 = 0;
    m_dwB8 = 0;
    for (int i = 0; i < 10; ++i)
        m_adwSquadData[i] = 0;
    AIPlace_Clear(&m_Place16C);
    AIPlace_Clear(&m_SpawnPlace);
    AIPlace_Clear(&m_Place19C);
    AIPlace_Clear(&m_HomePlace);
    m_dwID = 0;
    m_pRef = NULL;
    m_pNest = NULL;
    m_pOwner = NULL;
    m_pMsg = NULL;
    m_fBCRadius = 0.0f;
    m_fHomeRange = 0.0f;
    m_fBattleRange = 0.0f;
    m_b148 = 0;
    m_dwPosCheckTime = 0;
    m_wPosCheckInterval = 0;
    m_b168 = 0;
    m_nTurnSign = 0;
    m_dw14C = 0;
    m_dwE4 = 0xFFFFFFFF;
    m_bStarted = 0;
    m_wMaxSkillRange = 0;
    m_pSavedSkill = NULL;

    m_pSkill = new CAISkill_Basic;
    m_pSkill->Reset();

    m_vecState.resize(AI_STATE_COUNT);
    m_vecSavedState.resize(AI_STATE_COUNT);
    // The sizes the states are allocated with (0x1C .. 0x50); PICKITEM is stored before
    // AUTOCOMMAND.
    m_vecState.at(AI_STATE_SPAWN) = new CAIState_SPAWN(this);
    m_vecState.at(AI_STATE_IDLE) = new CAIState_IDLE(this);
    m_vecState.at(AI_STATE_WANDER) = new CAIState_WANDER(this);
    m_vecState.at(AI_STATE_BATTLE) = new CAIState_BATTLE(this);
    m_vecState.at(AI_STATE_FLEE) = new CAIState_FLEE(this);
    m_vecState.at(AI_STATE_HOMING) = new CAIState_HOMING(this);
    m_vecState.at(AI_STATE_MOVING) = new CAIState_MOVING(this);
    m_vecState.at(AI_STATE_EMOTION) = new CAIState_EMOTION(this);
    m_vecState.at(AI_STATE_HOLDON) = new CAIState_HOLDON(this);
    m_vecState.at(AI_STATE_FOLLOW) = new CAIState_FOLLOW(this);
    m_vecState.at(AI_STATE_WATCHOUT) = new CAIState_WATCHOUT(this);
    m_vecState.at(AI_STATE_PATROL) = new CAIState_PATROL(this);
    m_vecState.at(AI_STATE_PICKITEM) = new CAIState_PICKITEM(this);
    m_vecState.at(AI_STATE_AUTOCOMMAND) = new CAIState_AUTOCOMMAND(this);
    m_vecState.at(AI_STATE_PENDING) = new CAIState_PENDING(this);
    m_vecState.at(AI_STATE_DEAD) = new CAIState_DEAD(this);

    m_pCurState = NULL;
    m_apfnHandler[0] = &CTactics::Handler_546330;
    m_apfnHandler[1] = &CTactics::Handler_546460;
    m_apfnHandler[2] = &CTactics::Handler_5464E0;
    m_apfnHandler[3] = &CTactics::Handler_546790;
    m_apfnHandler[4] = &CTactics::Handler_546A30;
    m_apfnHandler[6] = &CTactics::Handler_546CA0;
    m_apfnHandler[7] = &CTactics::Handler_546E60;
    m_apfnHandler[5] = &CTactics::Handler_547070;
}

AI::CTactics::~CTactics()
{
    CTactics::Reset();
    // The original builds a checked iterator of the states first (asserts begin <= end).
    for (BYTE i = 0; i < AI_STATE_COUNT; ++i)
    {
        CAIState* pState = m_vecState.at(i);
        if (pState)
            delete pState;
    }
    m_vecState.erase(m_vecState.begin(), m_vecState.end());
    m_vecSavedState.erase(m_vecSavedState.begin(), m_vecSavedState.end());
    if (m_pSkill)
    {
        delete m_pSkill;
        m_pSkill = NULL;
    }
    if (m_pSavedSkill)
    {
        delete m_pSavedSkill;
        m_pSavedSkill = NULL;
    }
}

CMsg* AI::CTactics::AllocCmdMsg(WORD wOpcode)
{
    CMsg* pMsg = GameAI_AllocCmdMsg(GetSingleton_CGameAI());
    *pMsg->m_pOpcode = wOpcode;
    return pMsg;
}

LONG AI::CTactics::ReleaseCmdMsg(CMsg* pMsg)
{
    return GameAI_ReleaseCmdMsg(GetSingleton_CGameAI(), pMsg);
}

int AI::CTactics::OnEvent(int nEvent, DWORD dwParam1, DWORD dwParam2)
{
    if (!m_pCurState)
    {
        BSAssertFail();
        return 1;
    }
    return m_pCurState->OnEvent(nEvent, dwParam1, dwParam2);
}

DWORD_PTR AI::CTactics::Destroy()
{
    // The upper bytes of the original's eax are left over from the reservation.
    Reset();
    return GetSingleton_CGameAI()->ReserveDeleteTactics(m_dwID);
}

DWORD AI::CTactics::Slot09()
{
    return GetID();
}

BYTE AI::CTactics::Init(CGObjChar* pOwner, RefTacticsRow* pRef, CNest* pNest,
                        const GOBJ_PLACE* pPlace, float fRadius)
{
    if (pOwner->IsPC() == 1 || !pRef)
    {
        BSAssertFail();
        GetSingleton_CGameAI()->ReserveDeleteTactics(m_dwID);
        return FALSE;
    }
    m_pRef = pRef;
    m_pOwner = pOwner;
    m_pNest = pNest;
    const GOBJ_PLACE* pHome = pNest ? &pNest->m_Place : pPlace;
    m_HomePlace = *pHome;
    float fHomeRadius;
    if (pOwner->IsSiegeObjectType4() == 1)
        fHomeRadius = 5.0f;
    else if (m_pNest)
        fHomeRadius = (float)(int)m_pNest->m_pRef->Radius;
    else if (fRadius > 0.0f)
        fHomeRadius = fRadius;
    else if ((int)m_pRef->dw84 <= 0)
        fHomeRadius = 200.0f;
    else
        fHomeRadius = (float)(int)m_pRef->dw84;
    m_fHomeRadius = fHomeRadius;
    m_TimeManager.Initialize();
    return TRUE;
}

INT_PTR AI::CTactics::Reset()
{
    // The result is the eax of the last step (ProcessCmds leaves 0).
    INT_PTR nResult = 0;
    CCmdSource::ProcessCmds();
    m_bStarted = 0;
    if (m_pMsg)
    {
        nResult = m_pMsg->Release();
        m_pMsg = NULL;
    }
    if (m_pSavedSkill)
    {
        if (!m_pSkill)
            BSAssertFail();
        if (m_pSkill)
        {
            delete m_pSkill;
            m_pSkill = NULL;
        }
        m_pSkill = m_pSavedSkill;
        m_pSavedSkill = NULL;
        nResult = (INT_PTR)m_pSkill;
    }
    if (m_pOwner)
    {
        ReleaseNest();
        AIStateManager_RestoreStates(GetSingleton_CAIStateManager(), this, &m_vecState,
                                     &m_vecSavedState);
        m_pOwner = NULL;
        LeaveSquad();
        m_pRef = NULL;
        m_TimeManager.Reset();
        for (int i = 0; i < 10; ++i)
            m_adwSquadData[i] = 0;
        nResult = 0;
    }
    return nResult;
}

BYTE AI::CTactics::Update()
{
    if (!m_pOwner)
    {
        // BUG(GS-951): the log reads the reference tactics, which is NULL whenever the owner is.
        LogPrintf(0x2000001, "Tactics[ %d ] Char null pointer ", m_pRef->TacticsID);
        return 1;
    }
    if (m_pOwner->IsNPCNPC() != 1 && m_bStarted)
    {
        if (m_pNest
            && (short)(m_pNest->m_Place.wRegionID ^ GObj_Place(m_pOwner).wRegionID) < 0)
        {
            // The owner and the nest are no longer both in the field or both in a dungeon.
            ReleaseNest();
            return 1;
        }
        if (CheckPending() != 1 && !ProcessMsg())
            m_pCurState->Update();
    }
    return 1;
}

int AI::CTactics::Start()
{
    if (!m_pRef)
        return BSAssertFail();
    SetupSkills();
    ResetSquad();
    AIStateManager_InstallCustomStates(GetSingleton_CAIStateManager(), this, &m_vecState,
                                       &m_vecSavedState);
    if (m_pRef->dw14 && m_pOwner->IsMonster() == 1 && !(0.0f < m_pOwner->m_fRunSpeed))
    {
        // A monster that does not move: the battle range goes into the reference tactics.
        m_pRef->dw7C = (int)m_fBattleRange;
        if (m_pRef->b79 != 1)
            BSAssertFail();
    }
    if (m_pOwner->IsMonster() == 1)
    {
        if (m_pRef->b80 == 2 && m_pRef->b79 == 1)
            BSAssertFail();
        if (m_pRef->b18 == 0 && m_pRef->b89 == 1)
            BSAssertFail();
    }
    SetupActions();
    m_pCurState = NULL;
    m_dw14C = 0;
    m_pMsg = NULL;
    m_dwE4 = 0xFFFFFFFF;
    m_b168 = m_pRef->b18;
    if (m_b168 == 2)
        m_b168 = (BYTE)(rand() % 100 >= (int)m_pRef->dw1C);
    m_b148 = 0;
    m_nTurnSign = (rand() % 2 != 0) ? 1 : -1;
    m_dwPosCheckTime = g_dwAITick;
    m_wPosCheckInterval = (WORD)(rand() % 1000 + 1000);
    m_Place19C = GObj_Place(m_pOwner);
    m_SpawnPlace = GObj_Place(m_pOwner);
    m_bStarted = 1;
    m_TimeManager.SetTimer(300, 0, 0, g_dwAITick, 0);
    m_TimeManager.SetTimer(1500, 6, 0, g_dwAITick, 0);
    m_TimeManager.SetTimer(30, 7, 0, g_dwAITick, 0);
    DWORD dwNow = g_dwAITick;
    UINT nInterval;
    int nRandom;
    if ((m_pRef->dw90 & 4) || (m_pRef->dw90 & 0x80))
    {
        nRandom = abs(rand()) % 41;
        nInterval = 200;
    }
    else
    {
        nRandom = abs(rand()) % 491;
        nInterval = 1000;
    }
    m_TimeManager.SetTimer(nInterval, 1, nRandom + 10, dwNow, 0);
    return (int)(INT_PTR)ChangeState(AI_STATE_SPAWN, 0, 0);
}

RefTacticsRow* AI::CTactics::InitSkills()
{
    return SetupSkills();
}

CGObjChar* AI::CTactics::SetupActions()
{
    RefTacticsRow* pRef = m_pRef;
    m_apfnAction[0] = &CTactics::Act_5472A0;
    m_apfnAction[1] = &CTactics::Act_5473C0;
    m_apfnAction[2] = &CTactics::Act_547570;
    m_apfnAction[3] = &CTactics::Act_547860;
    m_apfnAction[5] = &CTactics::Act_548090;
    m_apfnAction[6] = &CTactics::Act_548120;
    m_apfnAction[7] = &CTactics::Act_5483C0;
    m_apfnAction[8] = &CTactics::Act_5485B0;
    m_apfnAction[9] = &CTactics::Act_548950;
    m_apfnAction[10] = &CTactics::Act_5489B0;
    m_apfnAction[11] = &CTactics::Act_548BE0;
    m_apfnAction[12] = &CTactics::Act_5496C0;
    m_apfnAction[13] = &CTactics::Act_549AC0;
    m_apfnAction[14] = &CTactics::Act_54A440;
    m_apfnAction[15] = &CTactics::Act_54A570;
    if (pRef->dw14)
        m_apfnAction[4] = &CTactics::Act_5478F0;
    else
        m_apfnAction[4] = &CTactics::Act_None;
    if (pRef->dw90 & 4)
    {
        m_apfnAction[6] = &CTactics::Act_5481A0;
    }
    else if (pRef->dw90 & 0x80)
    {
        m_apfnAction[6] = &CTactics::Act_548270;
    }
    else if (pRef->TacticsID == 0x21 || pRef->TacticsID == 0x3F || pRef->TacticsID == 0x71)
    {
        m_apfnAction[4] = &CTactics::Act_547AD0;
        m_apfnAction[6] = &CTactics::Act_548340;
    }
    if (GObj_Place(m_pOwner).wRegionID & 0x8000)
    {
        // In a dungeon.
        m_apfnAction[7] = &CTactics::Act_5484B0;
        m_apfnAction[11] = &CTactics::Act_549460;
        m_apfnAction[12] = &CTactics::Act_549970;
        m_apfnAction[15] = &CTactics::Act_None;
    }
    return m_pOwner;
}

DWORD AI::CTactics::SetID(DWORD dwID)
{
    m_dwID = dwID;
    return dwID;
}

void AI::CTactics::SetMsg(CAIMsg* pMsg)
{
    if (pMsg)
    {
        if (m_pMsg)
            m_pMsg->Release();
        m_pMsg = pMsg;
        ++pMsg->m_nRefCount;
    }
}

int AI::CTactics::CheckPositionTimer()
{
    DWORD dwNow = g_dwAITick;
    if (dwNow - m_dwPosCheckTime <= m_wPosCheckInterval)
        return -1;
    m_dwPosCheckTime = dwNow;
    return CheckPosition() == true ? 1 : 0;
}

RefTacticsRow* AI::CTactics::SetupSkills()
{
    if (m_pSavedSkill)
        BSAssertFail();

    // The summoning tactics run a summon skill; the basic skill waits in m_pSavedSkill.
    switch (m_pRef->TacticsID)
    {
    case 0x21:
    case 0x3F:
    case 229:
    case 26600:
    case 32900:
    case 33000:
    case 33100:
    case 33200:
    case 33300:
    case 33500:
        m_pSavedSkill = m_pSkill;
        m_pSkill = new CAISkill_Unique_Summon_A;
        break;
    case 0x71:
    case 0x9A:
    case 0xB9:
        m_pSavedSkill = m_pSkill;
        m_pSkill = new CAISkill_Unique_Summon_B;
        break;
    case 38670:
    case 38690:
        m_pSavedSkill = m_pSkill;
        m_pSkill = new CAISkill_Unique_Summon_C;
        break;
    }
    m_pSkill->Reset();

    CGObjChar* pOwner = m_pOwner;
    m_fHomeRange = 0.0f;
    void* pSkillBlock = &pOwner->m_SkillBlock;
    WORD wParam = (WORD)(int)pOwner->m_Param.GetValue(33);
    m_fBattleRange = (float)((double)m_fBCRadius + (double)(int)wParam);

    const RefObjChar* pRefObj =
        *(const RefObjChar* const*)((const BYTE*)pOwner->m_pRecord + 0x18);
    for (int i = 0; i < 10; ++i)
    {
        const CSkillData* pSkill =
            SkillBlock_GetUsableSkill(pSkillBlock, (DWORD)pRefObj->DefaultSkill[i]);
        if (pSkill)
            AddSkill(pSkill);
    }

    GameRefExtraSkillMap& mapExtra =
        GameReferenceData_GetExtraSkillMap(GetSingleton_CGameReferenceData());
    GameRefExtraSkillMap::iterator it = mapExtra.find((DWORD)pRefObj->ID);
    if (it != mapExtra.end())
    {
        const RefObjCharExtraSkill* pExtra = it->second;
        if (pExtra)
        {
            for (int i = 0; i < 20; ++i)
            {
                const CSkillData* pSkill =
                    SkillBlock_GetUsableSkill(pSkillBlock, (DWORD)pExtra->aSkillID[i]);
                if (pSkill)
                    AddSkill(pSkill);
            }
        }
    }

    m_fBCRadius = (float)(int)m_pOwner->GetBCRadius();
    m_fHomeRange = (float)((double)m_fBCRadius + (double)(int)m_pRef->dw14);
    return m_pRef;
}

void AI::CTactics::AddSkill(const CSkillData* pSkill)
{
    if (SkillData_GetTypeMask(pSkill))
    {
        BYTE byType = m_pOwner->GetMonsterType();
        if (!(g_adwAISkillUserBit[byType] & *SkillData_GetTypeMask(pSkill)))
            return;
    }
    if (SkillData_GetClassMask(pSkill))
    {
        BYTE byClass = m_pOwner->GetMonsterClass();
        if (!(g_adwAISkillUserBit[2 + byClass] & *SkillData_GetClassMask(pSkill)))
            return;
    }
    WORD wRange = SkillData_GetRange(pSkill);
    if (m_wMaxSkillRange < wRange)
        m_wMaxSkillRange = wRange;
    if (m_pRef->dw14 && (float)(int)wRange > m_fBattleRange)
        m_fBattleRange = (float)(int)wRange;
    m_pSkill->AddSkill(pSkill, RefTactics_FindAISkill(m_pRef, SkillData_GetID(pSkill)));
}

int AI::CTactics::ResetSquad()
{
    LeaveSquad();
    m_bAC = 0;
    for (int i = 0; i < 10; ++i)
        m_adwSquadData[i] = 0;
    m_pSquad = NULL;
    m_dwSquadSlot = 0;
    m_pSkill->m_dwTarget = 0;
    return 0;
}

AI::CAISkill* AI::CTactics::ClearSkillTarget()
{
    CAISkill* pSkill = m_pSkill;
    if (pSkill)
        pSkill->m_dwTarget = 0;
    return pSkill;
}

void AI::CTactics::SendSkillCmds()
{
    if (m_pSkill && m_pOwner)
        m_pSkill->SendSkillCmds(this);
}

void AI::CTactics::UseDeadSkill()
{
    if (m_pSkill && m_pOwner)
        m_pSkill->UseDeadSkill(m_pOwner);
}

BYTE AI::CTactics::ReleaseNest()
{
    BYTE byResult = 0;
    if (m_pNest)
        byResult = m_pNest->OnLeave(m_pOwner, Slot09());
    m_pNest = NULL;
    m_b148 = 0;
    return byResult;
}

int AI::CTactics::ProcessMsg()
{
    if (!m_pMsg)
        return 0;
    switch (m_pMsg->m_wType)
    {
    case 1:
        OnMsg1(m_pMsg);
        break;
    case 2:
        OnMsg2(m_pMsg);
        break;
    case 3:
        OnMsg3(m_pMsg);
        break;
    case 4:
        OnMsg4(m_pMsg);
        break;
    }
    m_pMsg->Release();
    m_pMsg = NULL;
    return 1;
}

CAIState* AI::CTactics::ChangeState(int nState, DWORD dwParam1, DWORD dwParam2)
{
    if (nState < 0 || nState >= AI_STATE_COUNT)
        BSAssertFail();
    if (m_pCurState && m_pCurState->GetStateID() == AI_STATE_DEAD)
        return NULL;
    m_b148 = 0;
    if (m_pCurState)
        m_pCurState->Leave();
    m_pCurState = m_vecState.at(nState);
    if (m_pCurState->Enter(dwParam1, dwParam2) < 0)
    {
        m_pCurState = m_vecState.at(AI_STATE_IDLE);
        m_pCurState->Enter(dwParam1, dwParam2);
    }
    return m_pCurState;
}
