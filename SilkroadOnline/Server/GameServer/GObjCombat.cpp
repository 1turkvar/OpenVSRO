#include "GameServer/GObjCombat.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RecordT.h"
#include "GameServer/CmdSource.h"
#include "GameServer/EventArg.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GCharAutoCommandActor.h"   // SkillBlock_GetBasicAttackSkillID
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
void SendDamageNotice(CGObjChar* pTo, CGObjChar* pChar, int nDamage)
{
    CMsg* pMsg = pTo->AllocMsgForPeer(0x3058);
    pMsg->WriteBytes(&pChar->m_dwGameID, 4);
    pMsg->WriteBytes(&nDamage, 4);
    pTo->SendMsgToPeer(pMsg);
}

// The common start of CGObjChar slots 317 / 318: HP down, the last attacker, the notices and
// the attacker's slot 322. TRUE when the hit killed the character (it had HP before).
BOOL ApplyDamage(CGObjChar* pChar, CGObjChar* pAttacker, int nDamage, WORD wHitKind,
                 BYTE* pHitInfo)
{
    if (nDamage > 0)
        pChar->OffsetHPMP(-nDamage, 0, wHitKind);                       // sub_4A87D0
    BOOL bHadHP = pChar->m_nLastHP != 0;
    pChar->m_dwLastAttackerID = 0;
    BOOL bKilled = 0;
    if (bHadHP && pChar->GetCurHP() <= 0)
        bKilled = 1;
    if (pAttacker && pAttacker->IsChar())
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
    }
    else if (wHitKind == 2 && pChar->IsPC())
    {
        SendDamageNotice(pChar, pChar, nDamage);
    }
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

// The record ID of a dead COS is cleared (asserted when the table is not updatable).
void ClearCOSRecordID(CGObjCOS* pCOS)
{
    CInstanceCOS* pRecord = (CInstanceCOS*)pCOS->m_pRecord;
    if (pRecord->ID)
        DBRecord_SetColumn(pRecord, CInstanceCOS::s_TableInfo, pRecord->ID, 0, 0);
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
// The death slots (306 default, 307 siege). The originals return what their last call leaves
// in eax; 0 here.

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
    CGObjChar::DieDefault();
    if (m_pOwner)
    {
        GetSingleton_CLogBuilder();
        DWORD dwRefObjID = GetRefObjID();
        ReleaseFromOwner(this, 101, m_dwLastAttackerID, dwRefObjID, 1);
    }
    ClearCOSRecordID(this);
    return 0;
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
    ClearCOSRecordID(this);
    return CGObjChar::DieInSiege();
}

// CGObjCOS_Pet::vf306 / vf307 (0x529F70 / 0x52D120, also the gold and silk pets): dead (life
// state 2), log 215, released with flag 8.
int CGObjCOS_Pet::DieDefault()
{
    CGObjChar::DieDefault();
    SetLifeState(2, 0xFF, 0.0f);
    if (m_pOwner)
        ReleaseFromOwner(this, 215, m_dwLastAttackerID, (DWORD)this, 8);
    return 0;
}

int CGObjCOS_Pet::DieInSiege()
{
    CGObjChar::DieInSiege();
    SetLifeState(2, 0xFF, 0.0f);
    if (m_pOwner)
        ReleaseFromOwner(this, 215, m_dwLastAttackerID, (DWORD)this, 8);
    return 0;
}

// The body at 0x529F10 / 0x52D0C0 (CGObjCOS_Summoned slots 306 / 307, also the slot 307 of the
// follower and the assaulter): dead, released without a log.
int CGObjCOS_Summoned::DieDefault()
{
    CGObjChar::DieDefault();
    SetLifeState(2, 0xFF, 0.0f);
    if (m_pOwner)
    {
        DWORD dwReason = 2;
        PC_ReleaseCOS(&dwReason, 1, 1, (CGObjPC*)m_pOwner, m_dwGameID);
        SendRemovedToOwner();
        m_pOwner = NULL;
    }
    return 0;
}

int CGObjCOS_Summoned::DieInSiege()
{
    CGObjChar::DieInSiege();
    SetLifeState(2, 0xFF, 0.0f);
    if (m_pOwner)
    {
        DWORD dwReason = 2;
        PC_ReleaseCOS(&dwReason, 1, 1, (CGObjPC*)m_pOwner, m_dwGameID);
        SendRemovedToOwner();
        m_pOwner = NULL;
    }
    return 0;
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
    BSAssertFail();
    return 0;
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
        if (GetState() == 1)
            return 0;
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
// kind (WORD), nArg5 the hit info. The originals return what their last call leaves; 3 when a
// handler of event 2 took the kill, else 0 here.

// CGObjChar::vf317 (0x52A240)
int CGObjChar::TakeDamageDefault(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    CGObjChar* pAttacker = (CGObjChar*)nArg1;
    if (pAttacker == this || GetLifeState() == 2)
        return 0;
    BOOL bKilled = ApplyDamage(this, pAttacker, nArg2, (WORD)nArg4, (BYTE*)nArg5);
    if (!bKilled)
        return 0;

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
    if (IsMonster() && pAttacker && pAttacker->IsPC())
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
    BOOL bKilled = ApplyDamage(this, pAttacker, nDamage, (WORD)nArg4, (BYTE*)nArg5);
    GetSingleton_CSiegeFortressMgr();
    void* pEntry = SiegeFortressMgr_Sub630F90(this);
    if (pAttacker && pAttacker->IsPC() && pEntry)
        SiegeFortressMgr_Sub6317D0(pAttacker, GetSingleton_CSiegeFortressMgr(), this, nDamage);
    if (!bKilled)
        return 0;
    GOBJ_POSITION pos;
    CGameWorldMgr* pWorldMgr = GetSingleton_CGameWorldMgr();
    GetWorldID(&pos);
    DWORD dwFortressID = GameWorldMgr_OnLoginInSiegeWorld(pWorldMgr, (WORD)*(DWORD*)&pos);
    if (SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()) && IsPC())
    {
        if (!pAttacker)
        {
            DieInSiege();
            return 0;
        }
        if (pAttacker->IsPC())
            SiegeFortressMgr_Sub635290(dwFortressID, GetSingleton_CSiegeFortressMgr(),
                                       pAttacker, this);
    }
    if (pAttacker && pAttacker->IsPC() && pEntry)
        SiegeFortressMgr_Sub631050(GetSingleton_CSiegeFortressMgr(), dwFortressID, pAttacker,
                                   this, pEntry);
    DieInSiege();
    return 0;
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
    if (IsThiefMonster() || IsHunterMonster())
        m_dwLifeTime = 20000;
    return 0;
}

int CGObjMob::TakeDamageInSiege(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5)
{
    CGObjNPC::TakeDamageInSiege(nArg1, nArg2, nArg3, nArg4, nArg5);
    if (IsThiefMonster() || IsHunterMonster())
        m_dwLifeTime = 20000;
    return 0;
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
    CGObjNPC::TakeDamageDefault((int)pAttacker, nArg2, nArg3, nArg4, nArg5);
    return 0;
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
    CGObjNPC::TakeDamageInSiege((int)pAttacker, nArg2, nArg3, nArg4, nArg5);
    return 0;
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
        if (SkillBlock_GetBasicAttackSkillID(&pAttacker->m_SkillBlock) != dwSkillID)
            return 0;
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
    if (SkillBlock_GetBasicAttackSkillID(&pAttacker->m_SkillBlock) != dwSkillID)
        return 0;
    CGObjNPC::TakeDamageInSiege(nArg1, nArg2, nArg3, nArg4, nArg5);
    if (IsSiegeStructType1())
    {
        CSiegeFortressMgr* pMgr = GetSingleton_CSiegeFortressMgr();
        SiegeFortressMgr_Sub6352C0(GetFortressID(), pAttacker, nArg2, pMgr);
    }
    return 0;
}
