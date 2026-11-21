#include "GameServer/GObjCombat.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/GuildCommon.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RecordT.h"
#include "ServerCommon/RefDataObj.h"         // RefTypeID_Is
#include "GameServer/CmdSource.h"
#include "GameServer/AQCharData.h"              // GObjPC_GetGuildID
#include "GameServer/EventArg.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GCharAutoCommandActor.h"   // SkillBlock_GetBasicAttackSkillID
#include "GameServer/GItemEquip.h"              // GObjPC_IsInFreeBattleTeam
#include "GameServer/GItemExpendable.h"         // GameObjIDAllocator_CanSee, the guild IDs
#include "GameServer/GObjCOS.h"
#include "GameServer/GObjCOS_Captured.h"
#include "GameServer/GObjCOS_Mercenary.h"
#include "GameServer/GObjCOS_Pet.h"
#include "GameServer/GObjCOS_Summoned.h"
#include "GameServer/GObjMob.h"
#include "GameServer/GObjNPC.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPC_Calls.h"           // GameWorld_RaiseEvent
#include "GameServer/GObjPCState.h"             // GObjPC_OnAttacked
#include "GameServer/GObjPC_Social.h"           // the arena checks
#include "GameServer/GObjSiegeBase.h"
#include "GameServer/GObjSiegeObject.h"
#include "GameServer/GObjSiegeStruct.h"
#include "GameServer/LogBuilder.h"

// GObjCombat.cpp: the death (306 / 307), damage (317 / 318), enemy (356 / 357) and attack check
// (394 .. 396) slots of the characters other than the player (GObjPC_Combat.cpp has those).
// The damage slots take (attacker, damage, unused, hit kind, hit info): a hit kind of 2 sends
// the damage notice 0x3058, the hit info (+0x58 the JID of its caster, +0x5C) goes on to the
// attacker's slot 322 when it is the attacker's own.

namespace
{

// The damage notice (0x3058): the game ID of the hit character and the damage.
BOOL SendDamageNotice(CGObjChar* pTo, CGObjChar* pChar, int nDamage)
{
    CMsg* pMsg = pTo->AllocMsgForPeer(0x3058);
    pMsg->WriteBytes(&pChar->m_dwGameID, 4);
    pMsg->WriteBytes(&nDamage, 4);
    return pTo->SendMsgToPeer(pMsg);
}

// The common start of CGObjChar slots 317 / 318: HP down, the last attacker, the notices and
// the attacker's slot 322. TRUE when the hit killed the character (it had HP before).
// *pnLast is what the original has in eax at the end (slot 317 returns it when the hit did not
// kill): the damage, the result of the HP change, the HP, IsChar / IsPC or the notice's send;
// after the attacker's slot 322 (void here) 0.
BOOL ApplyDamage(CGObjChar* pChar, CGObjChar* pAttacker, int nDamage, WORD wHitKind,
                 BYTE* pHitInfo, int* pnLast)
{
    int nLast = nDamage;
    if (nDamage > 0)
        nLast = pChar->OffsetHPMP(-nDamage, 0, wHitKind);               // sub_4A87D0
    BOOL bHadHP = pChar->m_nLastHP != 0;
    pChar->m_dwLastAttackerID = 0;
    BOOL bKilled = 0;
    if (bHadHP)
    {
        nLast = pChar->GetCurHP();
        if (nLast <= 0)
            bKilled = 1;
    }
    if (pAttacker)
        nLast = pAttacker->IsChar();
    if (pAttacker && nLast)
    {
        if (pHitInfo && wHitKind == 2)
        {
            if (pAttacker->IsPC())
            {
                SendDamageNotice(pAttacker, pChar, nDamage);
                if (pAttacker->GetJID() != *(DWORD*)(pHitInfo + 0x58) ||
                    !*(DWORD*)(pHitInfo + 0x5C))
                    pHitInfo = NULL;
            }
            if (pChar->IsPC())
                SendDamageNotice(pChar, pChar, nDamage);
        }
        pChar->m_dwLastAttackerID = pAttacker->m_dwGameID;
        pAttacker->OnDamageDealt((DWORD)pChar, bKilled, (DWORD)pHitInfo);
        nLast = 0;
    }
    else if (wHitKind == 2)
    {
        nLast = pChar->IsPC();
        if (nLast)
            nLast = SendDamageNotice(pChar, pChar, nDamage);
    }
    *pnLast = nLast;
    return bKilled;
}

// The world event 0x10401 / the event handlers 2 of a kill: this, the attacker.
int FireKillEvent(CGObjChar* pChar, int nKind, CGObjChar* pAttacker)
{
    CGameEventArg arg;
    arg.WriteDWORD((DWORD)pChar);
    arg.WriteDWORD((DWORD)pAttacker);
    return pChar->m_EventHandlers.Fire(nKind, 2, &arg);
}

// The attacker of a COS hit is its owner (CGObjCOS +0x1CD8).
CGObjChar* COSOwnerOf(CGObjChar* pChar)
{
    return ((CGObjCOS*)pChar)->m_pOwner;
}

// The damage map of an NPC (CGObjNPC slots 317 / 318): the attacker (a COS counts for its owner,
// a monster under status 16 for the caster of the status) gets the damage.
CGObjChar* AddToDamageMap(CGObjNPC* pNPC, CGObjChar* pAttacker, int nDamage)
{
    if (!pAttacker)
        return pAttacker;
    if (pAttacker->IsCOS() == 1)
        pAttacker = COSOwnerOf(pAttacker);
    if (!pAttacker)
        return pAttacker;
    DWORD dwKey = pAttacker->m_dwGameID;
    if (pAttacker->IsMonster() == 1 && (pAttacker->m_AbnormalStatus.m_dwMask & 0x10000))
        dwKey = pAttacker->m_AbnormalStatus.m_aStatus[16].dwCasterID;
    NPCDamageMap::iterator it = pNPC->m_mapDamage.lower_bound(dwKey);
    if (it == pNPC->m_mapDamage.end())
    {
        GOBJ_NPC_DAMAGE damage;
        damage.dwAttackerID = dwKey;
        damage.dwDamage = nDamage;
        pNPC->m_mapDamage.insert(NPCDamageMap::value_type(dwKey, damage)); // sub_52B820
    }
    else
    {
        // BUG(GS-891): the key of the lower bound is not compared: the damage of a new
        // attacker goes to the entry of the next higher game ID.
        it->second.dwDamage += nDamage;
    }
    return pAttacker;
}

// The death of a COS with an owner (CGObjCOS slots 306 / 307): the log, the owner releases
// it (kind 2) and is told it is gone.
void ReleaseFromOwner(CGObjCOS* pCOS, BYTE byOperation, DWORD dw10, DWORD dw14, BYTE byFlag)
{
    GetSingleton_CLogBuilder()->LogChar(NULL, (CGObjPC*)pCOS->m_pOwner, byOperation, dw10,
                                        dw14);
    DWORD dwReason = 2;
    PC_ReleaseCOS(&dwReason, byFlag, 1, (CGObjPC*)pCOS->m_pOwner, pCOS->m_dwGameID);
    pCOS->SendRemovedToOwner();                                         // sub_4D2140
    pCOS->m_pOwner = NULL;
}

// The record ID of a dead COS is cleared (asserted when the table is not updatable). Returns
// nLast, or the assert's result (slot 306 ends with a jump to it).
int ClearCOSRecordID(CGObjCOS* pCOS, int nLast)
{
    CInstanceCOS* pRecord = (CInstanceCOS*)pCOS->m_pRecord;
    if (pRecord->ID)
    {
        if (!(CInstanceCOS::s_TableInfo.m_dwFlags & DBTABLE_UPDATE))
            return BSAssertFail();
        DBRecord_SetColumn(pRecord, CInstanceCOS::s_TableInfo, pRecord->ID, 0, 0);
    }
    return nLast;
}

// The siege structure death of slots 306 / 307 after the state check: the state and the
// fortress manager by the type of the structure.
void SiegeStructDestroyed(CGObjSiegeStruct* pStruct)
{
    CSiegeFortressMgr* pMgr = GetSingleton_CSiegeFortressMgr();
    DWORD dwRefEventStructID = pStruct->GetRefEventStructID();
    SiegeFortressMgr_Sub634F60(pStruct->GetFortressID(), pMgr, dwRefEventStructID);
}

void SiegeStructDestroyedOther(CGObjSiegeStruct* pStruct)
{
    if (pStruct->IsSiegeStructType3() == 0)
        pStruct->SetState(1, 0);
    else
        pStruct->SetState(3, 0);
    if (pStruct->IsSiegeStructType5())
    {
        CSiegeFortressMgr* pMgr = GetSingleton_CSiegeFortressMgr();
        DWORD dwRefEventStructID = pStruct->GetRefEventStructID();
        SiegeFortressMgr_Sub634FD0(pMgr, pStruct->GetFortressID(), dwRefEventStructID);
    }
    else
    {
        CSiegeFortressMgr* pMgr = GetSingleton_CSiegeFortressMgr();
        DWORD dwRefEventStructID = pStruct->GetRefEventStructID();
        SiegeFortressMgr_SaveStruct(pStruct->GetFortressID(), pMgr, dwRefEventStructID);
    }
}

void SiegeStructStop(CGObjSiegeStruct* pStruct)
{
    if (pStruct->m_pCmdSource)
        pStruct->m_pCmdSource->OnEvent(0, 0, 0);
    pStruct->StopActions(0);
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The death slots (306 default, 307 siege). The originals are void-like: they return what their
// last call leaves in eax. That value is returned where the call has one here; after a call
// that is void here (StopActions, BreakMobLink, SendRemovedToOwner) 0. A dead character (life
// state 2) leaves GetLifeState's eax: the high bytes of a pointer and the state; 0 here.

// CGObjChar::vf306 (0x529DE0): despawned, the death handler, the command source of a
// non-player; a player raises event 25, a monster breaks its pair link.
int CGObjChar::DieDefault()
{
    if (GetLifeState() != 2)
    {
        CGObj::Despawn();
        DWORD dwResult = 0;
        OnDeath((DWORD)&dwResult);
        if (m_pCmdSource && !IsPC())
            m_pCmdSource->OnEvent(0, 0, (WORD)dwResult);
        StopActions(0);
    }
    if (IsPC())
        RaiseEvent2(25, 0, this);
    if (IsMonster() && GObjMob_Sub4C2700(this))
        ((CGObjMob*)this)->BreakMobLink((int)Game_FindObjectByID(m_dwLastAttackerID));
    // IsMonster or sub_4C2700 is 0 when BreakMobLink is not called.
    return 0;
}

// CGObjChar::vf307 (0x52D010)
int CGObjChar::DieInSiege()
{
    if (GetLifeState() != 2)
    {
        CGObj::Despawn();
        DWORD dwResult = 0;
        OnDeath((DWORD)&dwResult);
        if (m_pCmdSource && !IsPC())
            m_pCmdSource->OnEvent(0, 0, (WORD)dwResult);
        StopActions(0);
    }
    return 0;
}

// CGObjCOS::vf306 (0x52A000, also the cart): log 101 (the last attacker, the RefObjID).
int CGObjCOS::DieDefault()
{
    int nLast = CGObjChar::DieDefault();
    if (m_pOwner)
    {
        GetSingleton_CLogBuilder();
        DWORD dwRefObjID = GetRefObjID();
        ReleaseFromOwner(this, 101, m_dwLastAttackerID, dwRefObjID, 1);
        nLast = 0;
    }
    return ClearCOSRecordID(this, nLast);
}

// CGObjCOS::vf307 (0x52D1B0): the owner first, then CGObjChar's.
int CGObjCOS::DieInSiege()
{
    if (m_pOwner)
    {
        GetSingleton_CLogBuilder();
        DWORD dwRefObjID = GetRefObjID();
        ReleaseFromOwner(this, 101, m_dwLastAttackerID, dwRefObjID, 1);
    }
    ClearCOSRecordID(this, 0);
    return CGObjChar::DieInSiege();
}

// CGObjCOS_Pet::vf306 / vf307 (0x529F70 / 0x52D120, also the gold and silk pets): dead (life
// state 2), log 215, released with flag 8.
int CGObjCOS_Pet::DieDefault()
{
    CGObjChar::DieDefault();
    int nLast = SetLifeState(2, 0xFF, 0.0f);
    if (m_pOwner)
    {
        ReleaseFromOwner(this, 215, m_dwLastAttackerID, (DWORD)this, 8);
        nLast = 0;
    }
    return nLast;
}

int CGObjCOS_Pet::DieInSiege()
{
    CGObjChar::DieInSiege();
    int nLast = SetLifeState(2, 0xFF, 0.0f);
    if (m_pOwner)
    {
        ReleaseFromOwner(this, 215, m_dwLastAttackerID, (DWORD)this, 8);
        nLast = 0;
    }
    return nLast;
}

// The body at 0x529F10 / 0x52D0C0 (CGObjCOS_Summoned slots 306 / 307, also the slot 307 of the
// follower and the assaulter): dead, released without a log.
int CGObjCOS_Summoned::DieDefault()
{
    CGObjChar::DieDefault();
    int nLast = SetLifeState(2, 0xFF, 0.0f);
    if (m_pOwner)
    {
        DWORD dwReason = 2;
        PC_ReleaseCOS(&dwReason, 1, 1, (CGObjPC*)m_pOwner, m_dwGameID);
        SendRemovedToOwner();
        m_pOwner = NULL;
        nLast = 0;
    }
    return nLast;
}

int CGObjCOS_Summoned::DieInSiege()
{
    CGObjChar::DieInSiege();
    int nLast = SetLifeState(2, 0xFF, 0.0f);
    if (m_pOwner)
    {
        DWORD dwReason = 2;
        PC_ReleaseCOS(&dwReason, 1, 1, (CGObjPC*)m_pOwner, m_dwGameID);
        SendRemovedToOwner();
        m_pOwner = NULL;
        nLast = 0;
    }
    return nLast;
}

// CGObjCOS_Mercenary::vf306 / vf307 (0x529ED0 / 0x52D080): log 0x53 {2, 0}, then the summoned
// body (a jump into it).
int CGObjCOS_Mercenary::DieDefault()
{
    if (m_pOwner)
        GetSingleton_CLogBuilder()->LogChar(NULL, (CGObjPC*)m_pOwner, 0x53, 2, 0);
    return CGObjCOS_Summoned::DieDefault();
}

int CGObjCOS_Mercenary::DieInSiege()
{
    if (m_pOwner)
        GetSingleton_CLogBuilder()->LogChar(NULL, (CGObjPC*)m_pOwner, 0x53, 2, 0);
    return CGObjCOS_Summoned::DieInSiege();
}

// CGObjCOS_Captured::vf306 (0x529EA0): event 25 to the owner (asserted without one).
int CGObjCOS_Captured::DieDefault()
{
    if (m_pOwner)
        return m_pOwner->RaiseEvent2(25, 0, this);
    return BSAssertFail();
}

// CGObjSiegeObject::vf306 (0x52D260, slot 307 too): the fortress removes the object.
int CGObjSiegeObject::DieDefault()
{
    if (GetLifeState() != 2)
    {
        CSiegeFortressMgr* pMgr = GetSingleton_CSiegeFortressMgr();
        DWORD dwObjectID = GetSiegeObjectID();
        SiegeFortressMgr_RemoveObject(GetFortressID(), pMgr, dwObjectID);
    }
    return 0;
}

int CGObjSiegeObject::DieInSiege()
{
    return DieDefault();
}

// CGObjSiegeStruct::vf306 (0x52A0A0)
int CGObjSiegeStruct::DieDefault()
{
    if (GetLifeState() == 2)
        return 0;
    if (IsSiegeStructType6())
    {
        SetState(1, 0);
        SiegeStructDestroyed(this);
    }
    else
    {
        SiegeStructDestroyedOther(this);
    }
    SiegeStructStop(this);
    return 0;
}

// CGObjSiegeStruct::vf307 (0x52D2B0): a structure of type 6 already in state 1 is left alone.
int CGObjSiegeStruct::DieInSiege()
{
    if (GetLifeState() == 2)
        return 0;
    if (IsSiegeStructType6())
    {
        WORD wState = GetState();
        if (wState == 1)
            return wState;
        SetState(1, 0);
        SiegeStructDestroyed(this);
    }
    else
    {
        SiegeStructDestroyedOther(this);
    }
    SiegeStructStop(this);
    return 0;
}

// ---------------------------------------------------------------------------------------------
// The damage slots (317 default, 318 siege). nArg1 the attacker, nArg2 the damage, nArg4 the hit
// kind (WORD), nArg5 the hit info. The originals are void-like: they return what their last call
// leaves in eax (3 when a handler of event 2 took the kill). That value is returned where the
// call has one here; after a call that is void here 0. Undefined (0 here): the attacker is the
// character itself in the slots that compare it first (eax is still the caller's), and a dead
// character (GetLifeState: the high bytes of a pointer and the state).

// CGObjChar::vf317 (0x52A240)
int CGObjChar::TakeDamageDefault(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    CGObjChar* pAttacker = (CGObjChar*)nArg1;
    // The hit info was loaded into eax before the compare.
    if (pAttacker == this)
        return nArg5;
    if (GetLifeState() == 2)
        return 0;
    int nLast;
    BOOL bKilled = ApplyDamage(this, pAttacker, nArg2, (WORD)nArg4, (BYTE*)nArg5, &nLast);
    if (!bKilled)
        return nLast;

    if (!m_EventHandlers.IsEventBlocked(0, 2) && FireKillEvent(this, 0, pAttacker) == 3)
        return 3;
    if (IsMonster() && pAttacker && pAttacker->IsPC())
    {
        RaisePartyEvent(pAttacker, 4);
        if (GetMonsterClass() == 3 &&
            !GameWorldMgr_CanReturnTo(GetSingleton_CGameWorldMgr(), m_WorldContext.m_wWorldID))
            RaiseEventToWorldUsers(54, 0, this);
    }
    if (IsPC() && pAttacker && pAttacker->IsPC())
        RaisePartyEvent(pAttacker, 53);
    DieDefault();
    if (!m_EventHandlers.IsEventBlocked(2, 2) && FireKillEvent(this, 2, pAttacker) == 3)
        return 3;
    int nMonster = IsMonster();
    if (!nMonster)
        return 0;
    if (!pAttacker)
        return nMonster;
    if (pAttacker->IsPC())
    {
        // The world event 0x10401: the world, the killer's JID, the game ID, the class.
        CGameEventArg arg;
        BYTE byClass = GetMonsterClass();
        DWORD dwJID = pAttacker->GetJID();
        DWORD dwGameID = m_dwGameID;
        GOBJ_POSITION pos;
        GetWorldID(&pos);
        arg.WriteDWORD(*(DWORD*)&pos);
        arg.WriteDWORD(dwJID);
        arg.WriteDWORD(dwGameID);
        arg.WriteBYTE(byClass);
        GetSingleton_CGameWorldMgr();
        GetWorldID(&pos);
        DWORD dwEvent = 0x10401;
        GameWorld_RaiseEvent(*(DWORD*)&pos, &arg, &dwEvent);
        RaisePartyEvent(pAttacker, 6);
    }
    return 0;
}

// CGObjChar::vf318 (0x52D460): no events; the fortress manager learns the hit and the kill.
int CGObjChar::TakeDamageInSiege(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    CGObjChar* pAttacker = (CGObjChar*)nArg1;
    int nDamage = nArg2;
    if (pAttacker == this || GetLifeState() == 2)
        return 0;
    int nLast;
    BOOL bKilled = ApplyDamage(this, pAttacker, nDamage, (WORD)nArg4, (BYTE*)nArg5, &nLast);
    GetSingleton_CSiegeFortressMgr();
    void* pEntry = SiegeFortressMgr_Sub630F90(this);
    // eax: the entry without an attacker, IsPC, the entry, or after sub_6317D0 (void here) 0.
    nLast = (int)pEntry;
    if (pAttacker)
    {
        nLast = pAttacker->IsPC();
        if (nLast && pEntry)
        {
            SiegeFortressMgr_Sub6317D0(pAttacker, GetSingleton_CSiegeFortressMgr(), this,
                                       nDamage);
            nLast = 0;
        }
    }
    if (!bKilled)
        return nLast;
    GOBJ_POSITION pos;
    CGameWorldMgr* pWorldMgr = GetSingleton_CGameWorldMgr();
    GetWorldID(&pos);
    DWORD dwFortressID = GameWorldMgr_OnLoginInSiegeWorld(pWorldMgr, (WORD)*(DWORD*)&pos);
    if (SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()) && IsPC())
    {
        if (!pAttacker)
            return DieInSiege();
        if (pAttacker->IsPC())
            SiegeFortressMgr_Sub635290(dwFortressID, GetSingleton_CSiegeFortressMgr(),
                                       pAttacker, this);
    }
    if (pAttacker && pAttacker->IsPC() && pEntry)
        SiegeFortressMgr_Sub631050(GetSingleton_CSiegeFortressMgr(), dwFortressID, pAttacker,
                                   this, pEntry);
    return DieInSiege();
}

// CGObjNPC::vf317 / vf318 (0x52A940 / 0x52D770): the damage map, then CGObjChar's with the
// owner of a COS as the attacker.
int CGObjNPC::TakeDamageDefault(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    CGObjChar* pAttacker = AddToDamageMap(this, (CGObjChar*)nArg1, nArg2);
    return CGObjChar::TakeDamageDefault((int)pAttacker, nArg2, nArg3, nArg4, nArg5);
}

int CGObjNPC::TakeDamageInSiege(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    CGObjChar* pAttacker = AddToDamageMap(this, (CGObjChar*)nArg1, nArg2);
    return CGObjChar::TakeDamageInSiege((int)pAttacker, nArg2, nArg3, nArg4, nArg5);
}

// CGObjMob::vf317 / vf318 (0x52A8E0 / 0x52D710): a hit thief or hunter monster lives 20 s more.
int CGObjMob::TakeDamageDefault(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    CGObjNPC::TakeDamageDefault(nArg1, nArg2, nArg3, nArg4, nArg5);
    int nResult = IsThiefMonster();
    if (!nResult)
        nResult = IsHunterMonster();
    if (nResult)
        m_dwLifeTime = 20000;
    return nResult;
}

int CGObjMob::TakeDamageInSiege(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    CGObjNPC::TakeDamageInSiege(nArg1, nArg2, nArg3, nArg4, nArg5);
    int nResult = IsThiefMonster();
    if (!nResult)
        nResult = IsHunterMonster();
    if (nResult)
        m_dwLifeTime = 20000;
    return nResult;
}

// CGObjCOS::vf317 / vf318 (0x52A1E0 / 0x52D400): the owner is attacked (by the owner of an
// attacking COS); the attacker stays itself when the COS has no owner.
int CGObjCOS::TakeDamageDefault(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    CGObjChar* pAttacker = (CGObjChar*)nArg1;
    if (pAttacker == this)
        return 0;
    if (pAttacker && m_pOwner)
    {
        if (pAttacker->IsCOS())
            pAttacker = COSOwnerOf(pAttacker);
        GObjPC_OnAttacked(pAttacker, (CGObjPC*)m_pOwner);
    }
    return CGObjNPC::TakeDamageDefault((int)pAttacker, nArg2, nArg3, nArg4, nArg5);
}

int CGObjCOS::TakeDamageInSiege(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    CGObjChar* pAttacker = (CGObjChar*)nArg1;
    if (pAttacker == this)
        return 0;
    if (pAttacker && m_pOwner)
    {
        if (pAttacker->IsCOS())
            pAttacker = COSOwnerOf(pAttacker);
        GObjPC_OnAttacked(pAttacker, (CGObjPC*)m_pOwner);
    }
    return CGObjNPC::TakeDamageInSiege((int)pAttacker, nArg2, nArg3, nArg4, nArg5);
}

// j_CGObjNPC::vf317 (0x52AA80): slot 317 of both siege classes jumps to CGObjNPC's.
int CGObjSiegeObject::TakeDamageDefault(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    return CGObjNPC::TakeDamageDefault(nArg1, nArg2, nArg3, nArg4, nArg5);
}

int CGObjSiegeStruct::TakeDamageDefault(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    return CGObjNPC::TakeDamageDefault(nArg1, nArg2, nArg3, nArg4, nArg5);
}

// The skill a character uses (skill block +0x2EC).
static DWORD GObjChar_GetCurSkillID(CGObjChar* pChar)
{
    return *(DWORD*)((BYTE*)pChar + 0xD1C);
}

// CGObjSiegeObject::vf318 (0x52D8B0): an object of type 2 takes from a player only the basic
// attack of the weapon.
int CGObjSiegeObject::TakeDamageInSiege(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    CGObjChar* pAttacker = (CGObjChar*)nArg1;
    if (pAttacker && pAttacker->IsPC() && IsSiegeObjectType2())
    {
        DWORD dwSkillID = GObjChar_GetCurSkillID(pAttacker);
        DWORD dwBasicID = SkillBlock_GetBasicAttackSkillID(&pAttacker->m_SkillBlock);
        if (dwBasicID != dwSkillID)
            return dwBasicID;
    }
    return CGObjNPC::TakeDamageInSiege(nArg1, nArg2, nArg3, nArg4, nArg5);
}

// CGObjSiegeStruct::vf318 (0x52D920): only the basic attack of a player hurts a structure; a
// structure of type 1 tells the fortress.
int CGObjSiegeStruct::TakeDamageInSiege(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    CGObjChar* pAttacker = (CGObjChar*)nArg1;
    // BUG(GS-892): the attacker is not tested for NULL (a damage tick whose caster is gone).
    if (!pAttacker->IsPC())
        return 0;
    DWORD dwSkillID = GObjChar_GetCurSkillID(pAttacker);
    DWORD dwBasicID = SkillBlock_GetBasicAttackSkillID(&pAttacker->m_SkillBlock);
    if (dwBasicID != dwSkillID)
        return dwBasicID;
    CGObjNPC::TakeDamageInSiege(nArg1, nArg2, nArg3, nArg4, nArg5);
    if (IsSiegeStructType1())
    {
        CSiegeFortressMgr* pMgr = GetSingleton_CSiegeFortressMgr();
        SiegeFortressMgr_Sub6352C0(GetFortressID(), pAttacker, nArg2, pMgr);
    }
    // IsSiegeStructType1's 0, or after sub_6352C0 (void here) 0.
    return 0;
}

// ---------------------------------------------------------------------------------------------
// The enemy slots (356 default, 357 siege): may the character (its AI) take the object as an
// enemy. dwArg1 is the object (CGObjChar*).

namespace
{

// The command source +0x2C -> +0x90 (the flags of the AI of a monster); 0x200: it attacks the
// objects of body mode 6 / 7.
DWORD CmdSource_GetAIFlags(CCmdSource* pSource)
{
    return *(DWORD*)(*(BYTE**)((BYTE*)pSource + 0x2C) + 0x90);
}

// The guild of a siege class (its owner guild ID).
CGuild* FindOwnerGuild(DWORD dwGuildID)
{
    return GuildManager_FindGuild(GetSingleton_CGuildManager(), dwGuildID);   // sub_411600
}

} // namespace

// CGObjChar::vf356 (0x5299E0, also NPCs and players): not a silk pet, not in a safe body mode
// (2 .. 4); body modes 6 / 7 only for a monster whose AI takes them; not the caster of status 9
// on the character, and the forced target when there is one.
int CGObjChar::IsEnemyDefault(DWORD dwArg1)
{
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    if (!pTarget || pTarget->IsSilkPet() == 1)
        return 0;
    BYTE byMode = pTarget->GetBodyMode();
    if (byMode >= 2 && byMode <= 4)
        return 0;
    if (byMode == 7 || byMode == 6)
    {
        if (IsMonster() == 1)
        {
            if (!m_pCmdSource)
            {
                BSAssertFail();
                return 0;
            }
            if (CmdSource_GetAIFlags(m_pCmdSource) & 0x200)
                return 1;
        }
        return 0;
    }
    if (!(m_AbnormalStatus.m_dwMask & 0x200) || !m_AbnormalStatus.m_aStatus[9].byActive ||
        pTarget->m_dwGameID != m_AbnormalStatus.m_aStatus[9].dwCasterID)
    {
        void* pForced = GObjChar_GetForcedTarget(this);
        if (!pForced || ForcedTarget_GetTargetID(pForced) == pTarget->m_dwGameID)
            return 1;
    }
    return 0;
}

// CGObjChar::vf357 (0x52CAB0): a jump to slot 356's body.
int CGObjChar::IsEnemyInSiege(DWORD dwArg1)
{
    return CGObjChar::IsEnemyDefault(dwArg1);
}

// CGObjMob::vf356 (0x5298C0): no player of slot 360 and no mercenary; with the filter on, a
// monster of type 1 spares the modified characters (+0x1C84 .. +0x1C8C; a COS for its owner)
// by its rarity class: 0 bit 0, 1 bit 1, 3 bit 2, 6 bit 3, while its level is not above the
// highest modifier.
int CGObjMob::IsEnemyDefault(DWORD dwArg1)
{
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    if (!CGObjChar::IsEnemyDefault(dwArg1) ||
        (pTarget->IsPC() && pTarget->m_SkillBlock.m_dw214) || pTarget->IsMercenary() == 1)
        return 0;
    if (m_byAllowFilter)
    {
        CGObjChar* pChar = pTarget;
        if (pTarget->IsNPC() && pTarget->IsCOS())
            pChar = COSOwnerOf(pTarget);
        if (IsMonsterType1() && pChar && pChar->m_bModified)
        {
            DWORD dwMask = pChar->m_dwModifierMask;
            DWORD dwMax = pChar->m_dwModifierMax;
            BOOL bClear;
            switch (m_byRarity & 0xF)
            {
            case 0:
                return !(dwMask & 1) || GetLevel() > dwMax;
            case 1:
                bClear = !(dwMask & 2);
                break;
            case 3:
                bClear = !(dwMask & 4);
                break;
            case 6:
                bClear = !(dwMask & 8);
                break;
            default:
                return 1;
            }
            if (!bClear && GetLevel() <= dwMax)
                return 0;
        }
    }
    return 1;
}

// CGObjMob::vf357 (0x52CA70): no siege structure and no siege object of type 2.
int CGObjMob::IsEnemyInSiege(DWORD dwArg1)
{
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    return pTarget->IsSiegeStruct() != 1 && pTarget->IsSiegeObjectType2() != 1 &&
           CGObjMob::IsEnemyDefault(dwArg1);
}

// CGObjCOS::vf356 (0x529AE0): not the owner.
int CGObjCOS::IsEnemyDefault(DWORD dwArg1)
{
    int nResult = CGObjChar::IsEnemyDefault(dwArg1);
    if (nResult)
        return m_pOwner != (CGObjChar*)dwArg1;
    return nResult;
}

// CGObjCOS::vf357 (0x52CAD0): slot 356's body; NULL is asserted.
int CGObjCOS::IsEnemyInSiege(DWORD dwArg1)
{
    if (dwArg1)
        return CGObjCOS::IsEnemyDefault(dwArg1);
    BSAssertFail();
    return 0;
}

// CGObjCOS_Mercenary::vf356 / vf357 (0x529AA0 / 0x52CAC0): no mercenary whose command source is
// of kind 9.
int CGObjCOS_Mercenary::IsEnemyDefault(DWORD dwArg1)
{
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    return CGObjCOS::IsEnemyDefault(dwArg1) &&
           (pTarget->IsMercenary() != 1 || CmdSource_GetKind(pTarget->m_pCmdSource) != 9);
}

int CGObjCOS_Mercenary::IsEnemyInSiege(DWORD dwArg1)
{
    return CGObjCOS_Mercenary::IsEnemyDefault(dwArg1);
}

// CGObjSiegeStruct::vf357 (0x52CD50): only during a siege, no siege object or structure.
int CGObjSiegeStruct::IsEnemyInSiege(DWORD dwArg1)
{
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    if (!SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()))
        return 0;
    if (pTarget->IsSiegeObject() || pTarget->IsSiegeStruct())
        return 0;
    return CGObjChar::IsEnemyDefault(dwArg1) != 0;
}

// CGObjSiegeObject::vf357 (0x52CAF0): the members of the owner guild and of its alliance are
// friends. During a siege: players, COS (for the owner) and the siege objects of other guilds;
// outside: only players of a hostile guild or in the murderer state (byte 0x0C 2).
int CGObjSiegeObject::IsEnemyInSiege(DWORD dwArg1)
{
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    if (SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()))
    {
        if (!CGObjChar::IsEnemyDefault(dwArg1))
            return 0;
        GetSingleton_CGuildManager();
        CGuild* pGuild = FindOwnerGuild(GetOwnerGuildID());
        if (!pGuild)
        {
            BSAssertFail();
            return 0;
        }
        if (pTarget->IsPC())
        {
            DWORD dwGuildID = Guild_GetID(pGuild);
            if (dwGuildID == GObjPC_GetGuildID((CGObjPC*)pTarget))
                return 0;
            if (!Guild_GetAllianceID(pGuild))
                return 1;
            DWORD dwAllianceID = Guild_GetAllianceID(pGuild);
            return GObjPC_GetAllianceID((CGObjPC*)pTarget) != dwAllianceID;
        }
        if (pTarget->IsCOS())
        {
            CGObjPC* pOwner = (CGObjPC*)COSOwnerOf(pTarget);
            DWORD dwGuildID = GObjPC_GetGuildID(pOwner);
            if (Guild_GetID(pGuild) == dwGuildID)
                return 0;
            if (!Guild_GetAllianceID(pGuild))
                return 1;
            DWORD dwAllianceID = GObjPC_GetAllianceID(pOwner);
            return dwAllianceID != Guild_GetAllianceID(pGuild);
        }
        if (pTarget->IsSiegeObject())
        {
            CGObjSiegeObject* pObject = (CGObjSiegeObject*)pTarget;
            DWORD dwGuildID = pObject->GetOwnerGuildID();
            if (Guild_GetID(pGuild) == dwGuildID)
                return 0;
            CGuild* pOtherGuild = FindOwnerGuild(pObject->GetOwnerGuildID());
            if (!pOtherGuild)
                return 0;
            if (!Guild_GetAllianceID(pGuild))
                return 1;
            DWORD dwAllianceID = Guild_GetAllianceID(pOtherGuild);
            return Guild_GetAllianceID(pGuild) != dwAllianceID;
        }
        return 1;
    }
    if (!GetOwnerGuildID())
        return 0;
    GetSingleton_CGuildManager();
    CGuild* pGuild = FindOwnerGuild(GetOwnerGuildID());
    if (!pGuild)
    {
        BSAssertFail();
        return 0;
    }
    if (!pTarget->IsPC())
        return 0;
    DWORD dwGuildID = Guild_GetID(pGuild);
    if (dwGuildID == GObjPC_GetGuildID((CGObjPC*)pTarget))
        return 0;
    if (Guild_GetAllianceID(pGuild))
    {
        DWORD dwAllianceID = Guild_GetAllianceID(pGuild);
        if (GObjPC_GetAllianceID((CGObjPC*)pTarget) == dwAllianceID)
            return 0;
    }
    if (pTarget->m_pLifeState[0x0C] == 2)
        return 1;
    return ((CGuildCommon*)pGuild)->IsHostileGuild(GObjPC_GetGuildID((CGObjPC*)pTarget)) == 1;
}

// ---------------------------------------------------------------------------------------------
// The attack check slots (394 default, 395 siege, 396 battle arena): may the character attack
// the target. nArg1 the target, nArg2 the flags (bit 0: no PK, bit 1: no murder), nArg3 the
// WORD error out (GObjCombat.h).

// The body mode test of the checks: either side in a safe body mode (the character 2, the
// target 2 .. 4).
BOOL GObjChar_IsSafeBodyMode(CGObjChar* pChar, CGObjChar* pTarget)
{
    return pChar->GetBodyMode() == 2 || pTarget->GetBodyMode() == 2 ||
           pTarget->GetBodyMode() == 3 || pTarget->GetBodyMode() == 4;
}

namespace
{

BOOL Refuse(WORD* pwError, WORD wError)
{
    *pwError = wError;
    return 0;
}

} // namespace

BOOL TypeID_Is1_2_3_7(const WORD* pwTypeID)
{
    return RefTypeID_Is(*pwTypeID, 1, 1, 2, 3, 7);
}

// CGObjChar::vf394 (0x5291D0, also NPCs): no skill object, silk pet or COS 1-2-3-7, no safe body
// mode; a target of body mode 6 / 7 only when its skill block allows the character; two
// players of one free battle team (5: none) are friends; a COS in a safe body mode of its owner
// is refused.
int CGObjChar::CheckAttackableDefault(int nArg1, int nArg2, int nArg3)
{
    CGObjChar* pTarget = (CGObjChar*)nArg1;
    WORD* pwError = (WORD*)nArg3;
    *pwError = 0;
    if (!pTarget || pTarget == this || pTarget->IsSkillObject() || pTarget->IsSilkPet())
        return Refuse(pwError, 0x3006);
    WORD wTypeID;
    if (TypeID_Is1_2_3_7(pTarget->GetTID(&wTypeID)))
        return Refuse(pwError, 0x3006);
    if (GObjChar_IsSafeBodyMode(this, pTarget))
        return Refuse(pwError, 0x3020);
    if (pTarget->GetBodyMode() == 7 || pTarget->GetBodyMode() == 6)
    {
        // The test of the skill block's address (a pointer adjustment of the original).
        CGCharSkillBlock* pBlock = &pTarget->m_SkillBlock;
        if (!pBlock)
            return Refuse(pwError, 0x3009);
        if (!pBlock->IsIncompatibleWith(this))                          // sub_59E130
            return Refuse(pwError, 0x3006);
    }
    if (pTarget->IsPC() && IsPC() && GObjPC_IsInFreeBattleTeam((CGObjPC*)this))
    {
        BYTE byTeam = ((CGObjPC*)this)->m_byFreeBattleTeam;
        if (byTeam != 5 && byTeam == ((CGObjPC*)pTarget)->m_byFreeBattleTeam)
            return Refuse(pwError, 0x3020);
    }
    if (pTarget->IsCOS())
    {
        CGObjChar* pOwner = COSOwnerOf(pTarget);
        if (pOwner)
        {
            BYTE byMode = pOwner->GetBodyMode();
            if (byMode == 2 || byMode == 3 || byMode == 4)
                return Refuse(pwError, 0x3020);
            // The target is a COS here, so its IsPC is never TRUE (and the team test is the
            // opposite of the one above).
            if (pOwner->IsPC() && pTarget->IsPC() && GObjPC_IsInFreeBattleTeam((CGObjPC*)pOwner))
            {
                BYTE byTeam = ((CGObjPC*)pOwner)->m_byFreeBattleTeam;
                if (byTeam != 5 && byTeam != ((CGObjPC*)pTarget)->m_byFreeBattleTeam)
                    return Refuse(pwError, 0x3020);
            }
        }
    }
    return 1;
}

// CGObjChar::vf395 (0x52BF80): a jump to slot 394's body.
int CGObjChar::CheckAttackableInSiege(int nArg1, int nArg2, int nArg3)
{
    return CGObjChar::CheckAttackableDefault(nArg1, nArg2, nArg3);
}

// CGObjChar::vf396 (0x528D70, every class): in an arena world (sub_667700), in sight (0x3010),
// no NPC NPC, and the two are enemies in the arena.
int CGObjChar::CheckAttackableInBattleArena(int nArg1, int nArg2, int nArg3)
{
    CGObjChar* pTarget = (CGObjChar*)nArg1;
    WORD* pwError = (WORD*)nArg3;
    if (!pTarget)
        return Refuse(pwError, 0x3006);
    CBattleArenaManager* pMgr = GetSingleton_CBattleArenaManager();
    GOBJ_POSITION pos;
    if (!BattleArenaManager_Sub667700(pMgr, (const DWORD*)pTarget->GetWorldID(&pos)))
        return Refuse(pwError, 0x3006);
    if (GObjChar_IsSafeBodyMode(this, pTarget))
        return Refuse(pwError, 0x3020);
    if (!GameObjIDAllocator_CanSee(g_pCC387C, (GOBJ_PLACE*)&m_WorldContext.m_dw08,
                                   (GOBJ_PLACE*)&pTarget->m_WorldContext.m_dw08, 0))
        return Refuse(pwError, 0x3010);
    if (pTarget->IsNPCNPC())
        return Refuse(pwError, 0x3006);
    if (BattleArenaManager_Sub669C80(pTarget, this, GetSingleton_CBattleArenaManager()))
        return 1;
    return Refuse(pwError, 0x3006);
}

// CGObjMob::vf394 (0x529110): no player of slot 360, a hunter monster spares traders, a thief
// monster thieves; a monster attacks a monster only when one of them is under status 16.
int CGObjMob::CheckAttackableDefault(int nArg1, int nArg2, int nArg3)
{
    CGObjChar* pTarget = (CGObjChar*)nArg1;
    if (!CGObjChar::CheckAttackableDefault(nArg1, nArg2, nArg3) ||
        (pTarget->IsPC() && pTarget->m_SkillBlock.m_dw214) ||
        (IsHunterMonster() == 1 && pTarget->IsTraderSideJob() == 1) ||
        (IsThiefMonster() == 1 && pTarget->IsThiefSideJob() == 1))
        return 0;
    if (!(m_AbnormalStatus.m_dwMask & 0x10000) && pTarget->IsMonster() &&
        !(pTarget->m_AbnormalStatus.m_dwMask & 0x10000))
        return Refuse((WORD*)nArg3, 0x3006);
    return 1;
}

// CGObjMob::vf395 (0x52BF20): no siege structure and no siege object of type 2.
int CGObjMob::CheckAttackableInSiege(int nArg1, int nArg2, int nArg3)
{
    CGObjChar* pTarget = (CGObjChar*)nArg1;
    if (pTarget->IsSiegeStruct() != 1 && pTarget->IsSiegeObjectType2() != 1)
        return CGObjMob::CheckAttackableDefault(nArg1, nArg2, nArg3);
    return Refuse((WORD*)nArg3, 0x3006);
}

// CGObjCOS::vf394 (0x528F40): the owner's check (slot 394); a refusal goes to the command source
// (event 19) and a gold pet tells its owner (0xB0C5 {2, 2, 0x3009, game ID}).
int CGObjCOS::CheckAttackableDefault(int nArg1, int nArg2, int nArg3)
{
    CGObjChar* pTarget = (CGObjChar*)nArg1;
    WORD* pwError = (WORD*)nArg3;
    if (!m_pOwner || !pTarget)
        return Refuse(pwError, 0x3006);
    if (GObjChar_IsSafeBodyMode(this, pTarget))
        return Refuse(pwError, 0x3020);
    BYTE byTeam = ((CGObjPC*)m_pOwner)->m_byFreeBattleTeam;
    if (pTarget->IsPC() && m_pOwner->IsPC() && GObjPC_IsInFreeBattleTeam((CGObjPC*)m_pOwner) &&
        byTeam != 5 && byTeam == ((CGObjPC*)pTarget)->m_byFreeBattleTeam)
        return Refuse(pwError, 0x3020);
    if (m_pOwner->CheckAttackableDefault(nArg1, nArg2, nArg3))
        return 1;
    if (m_pCmdSource)
        m_pCmdSource->OnEvent(19, (DWORD)pTarget, *pwError);
    if (IsGoldPet())
    {
        CMsg* pMsg = m_pOwner->AllocMsgForPeer(0xB0C5);
        BYTE byResult = 2;
        BYTE byKind = 2;
        WORD wError = 0x3009;
        pMsg->WriteBytes(&byResult, 1);
        pMsg->WriteBytes(&byKind, 1);
        pMsg->WriteBytes(&wError, 2);
        pMsg->WriteBytes(&m_dwGameID, 4);
        m_pOwner->SendMsgToPeer(pMsg);
    }
    return 0;
}

// CGObjCOS::vf395 (0x52BDC0): a player or COS target must be in sight, then the owner's slot
// 395; no siege structure otherwise (0x3045).
int CGObjCOS::CheckAttackableInSiege(int nArg1, int nArg2, int nArg3)
{
    CGObjChar* pTarget = (CGObjChar*)nArg1;
    WORD* pwError = (WORD*)nArg3;
    if (!m_pOwner || !pTarget)
        return Refuse(pwError, 0x3006);
    if (GObjChar_IsSafeBodyMode(this, pTarget))
        return Refuse(pwError, 0x3020);
    if (!pTarget->IsPC() && !pTarget->IsCOS())
    {
        if (pTarget->IsSiegeStruct())
            return Refuse(pwError, 0x3045);
    }
    else if (!GameObjIDAllocator_CanSee(g_pCC387C, (GOBJ_PLACE*)&m_WorldContext.m_dw08,
                                        (GOBJ_PLACE*)&pTarget->m_WorldContext.m_dw08, 1))
    {
        // BUG(GS-894): out of sight is refused without an error code (*pwError is left).
        if (m_pCmdSource)
            m_pCmdSource->OnEvent(19, (DWORD)pTarget, *pwError);
        return 0;
    }
    if (m_pOwner->CheckAttackableInSiege(nArg1, nArg2, nArg3))
        return 1;
    if (m_pCmdSource)
        m_pCmdSource->OnEvent(19, (DWORD)pTarget, *pwError);
    return 0;
}

// CGObjSiegeStruct::vf395 (0x52C500): only during a siege (0x3043); a structure without an owner
// guild may be attacked by anyone; the owner guild, its alliance and their COS may not (0x303C).
int CGObjSiegeStruct::CheckAttackableInSiege(int nArg1, int nArg2, int nArg3)
{
    CGObjChar* pTarget = (CGObjChar*)nArg1;
    WORD* pwError = (WORD*)nArg3;
    if (!SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()))
        return Refuse(pwError, 0x3043);
    if (!GetOwnerGuildID())
        return 1;
    GetSingleton_CGuildManager();
    CGuild* pGuild = FindOwnerGuild(GetOwnerGuildID());
    if (!pGuild)
    {
        BSAssertFail();
        return Refuse(pwError, 0x3042);
    }
    if (pTarget->IsPC())
    {
        if (GObjChar_IsSafeBodyMode(this, pTarget))
            return Refuse(pwError, 0x3020);
        DWORD dwGuildID = GetOwnerGuildID();
        if (GObjPC_GetGuildID((CGObjPC*)pTarget) == dwGuildID)
            return Refuse(pwError, 0x303C);
        if (!GObjPC_GetAllianceID((CGObjPC*)pTarget))
            return 1;
        DWORD dwAllianceID = Guild_GetAllianceID(pGuild);
        if (GObjPC_GetAllianceID((CGObjPC*)pTarget) == dwAllianceID)
            return Refuse(pwError, 0x303C);
        return 1;
    }
    if (pTarget->IsCOS())
    {
        CGObjPC* pOwner = (CGObjPC*)COSOwnerOf(pTarget);
        DWORD dwGuildID = GetOwnerGuildID();
        if (GObjPC_GetGuildID(pOwner) == dwGuildID)
            return Refuse(pwError, 0x303C);
        if (!GObjPC_GetAllianceID(pOwner))
            return 1;
        DWORD dwAllianceID = GObjPC_GetAllianceID(pOwner);
        if (dwAllianceID == Guild_GetAllianceID(pGuild))
            return Refuse(pwError, 0x303C);
        return 1;
    }
    return 1;
}

// CGObjSiegeObject::vf395 (0x52C6A0): during a siege the owner guild and its alliance (and their
// COS / siege objects) are friends, players and COS must be in sight unless the object is of
// type 2, and siege structures are refused (0x3042). Outside a siege only players of a hostile
// guild or in the murderer state; *pwError is 0x3042 on those paths, also when they succeed.
int CGObjSiegeObject::CheckAttackableInSiege(int nArg1, int nArg2, int nArg3)
{
    CGObjChar* pTarget = (CGObjChar*)nArg1;
    WORD* pwError = (WORD*)nArg3;
    if (SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()))
    {
        if (!GetOwnerGuildID())
            return 1;
        GetSingleton_CGuildManager();
        CGuild* pGuild = FindOwnerGuild(GetOwnerGuildID());
        if (!pGuild)
        {
            BSAssertFail();
            return Refuse(pwError, 0x3042);
        }
        if (pTarget->IsPC())
        {
            if (GObjChar_IsSafeBodyMode(this, pTarget))
                return Refuse(pwError, 0x3020);
            if (!IsSiegeObjectType2() &&
                !GameObjIDAllocator_CanSee(g_pCC387C, (GOBJ_PLACE*)&m_WorldContext.m_dw08,
                                           (GOBJ_PLACE*)&pTarget->m_WorldContext.m_dw08, 1))
                return Refuse(pwError, 0x3042);
            DWORD dwGuildID = Guild_GetID(pGuild);
            if (dwGuildID == GObjPC_GetGuildID((CGObjPC*)pTarget))
                return Refuse(pwError, 0x303C);
            if (!Guild_GetAllianceID(pGuild))
                return 1;
            DWORD dwAllianceID = Guild_GetAllianceID(pGuild);
            if (GObjPC_GetAllianceID((CGObjPC*)pTarget) != dwAllianceID)
                return 1;
            return Refuse(pwError, 0x303C);
        }
        if (pTarget->IsCOS())
        {
            if (!IsSiegeObjectType2() &&
                !GameObjIDAllocator_CanSee(g_pCC387C, (GOBJ_PLACE*)&m_WorldContext.m_dw08,
                                           (GOBJ_PLACE*)&pTarget->m_WorldContext.m_dw08, 1))
                return Refuse(pwError, 0x3042);
            CGObjPC* pOwner = (CGObjPC*)COSOwnerOf(pTarget);
            DWORD dwGuildID = GObjPC_GetGuildID(pOwner);
            if (Guild_GetID(pGuild) == dwGuildID)
                return Refuse(pwError, 0x303C);
            if (!Guild_GetAllianceID(pGuild))
                return 1;
            DWORD dwAllianceID = GObjPC_GetAllianceID(pOwner);
            if (dwAllianceID != Guild_GetAllianceID(pGuild))
                return 1;
            return Refuse(pwError, 0x303C);
        }
        if (pTarget->IsSiegeObject())
        {
            CGObjSiegeObject* pObject = (CGObjSiegeObject*)pTarget;
            if (pObject->IsSiegeObjectType2())
                return Refuse(pwError, 0x3042);
            DWORD dwGuildID = pObject->GetOwnerGuildID();
            if (Guild_GetID(pGuild) == dwGuildID)
                return Refuse(pwError, 0x303C);
            CGuild* pOtherGuild = FindOwnerGuild(pObject->GetOwnerGuildID());
            if (!pOtherGuild)
            {
                BSAssertFail();
                return Refuse(pwError, 0x3042);
            }
            if (!Guild_GetAllianceID(pGuild))
                return 1;
            DWORD dwAllianceID = Guild_GetAllianceID(pOtherGuild);
            if (Guild_GetAllianceID(pGuild) != dwAllianceID)
                return 1;
            return Refuse(pwError, 0x303C);
        }
        if (pTarget->IsSiegeStruct())
            return Refuse(pwError, 0x3042);
        return 1;
    }
    if (!GetOwnerGuildID())
        return Refuse(pwError, 0x3043);
    GetSingleton_CGuildManager();
    CGuild* pGuild = FindOwnerGuild(GetOwnerGuildID());
    if (!pGuild)
    {
        BSAssertFail();
        return Refuse(pwError, 0x3042);
    }
    if (!pTarget->IsPC())
        return Refuse(pwError, 0x3043);
    *pwError = 0x3042;
    DWORD dwGuildID = Guild_GetID(pGuild);
    if (dwGuildID == GObjPC_GetGuildID((CGObjPC*)pTarget))
        return 0;
    if (Guild_GetAllianceID(pGuild))
    {
        DWORD dwAllianceID = Guild_GetAllianceID(pGuild);
        if (GObjPC_GetAllianceID((CGObjPC*)pTarget) == dwAllianceID)
            return 0;
    }
    if (pTarget->m_pLifeState[0x0C] == 2)
        return 1;
    if (((CGuildCommon*)pGuild)->IsHostileGuild(GObjPC_GetGuildID((CGObjPC*)pTarget)) == 1)
        return 1;
    return Refuse(pwError, 0x3043);
}
