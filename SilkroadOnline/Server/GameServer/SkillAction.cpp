#include "GameServer/SkillAction.h"

#include <list>
#include <map>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "GameServer/GObjChar.h"
#include "GameServer/GSkillObject.h"
#include "GameServer/ObjRelation.h"
#include "GameServer/SkillGlobal.h"

// The pieces of the attack result (CheckSkillPreEngageCondition, sub_5857B0) are written with
// the helpers below: the result (+05 its kind, +08 the list of the targets), a target (+08 its
// game ID, +58 the list of its hits) and a hit (+05 its kind; 7 a knock-back with +1A / +1C,
// 0 / 4 / 5 +06 | +20 << 8 and +08, 4 / 5 also +0C and the 12 bytes of the place +0E).
typedef std::list<BYTE*> SkillResultList;

// sub_587260
int __cdecl SkillActionHandler_Kind4(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                     int /*nZero*/)
{
    switch (nEvent)
    {
    case 3:
        EngageSkill(pChar, pAction);
        SkillBlock_AddAction(GObjChar_GetSkillBlock(pChar), pAction);
        return 0;
    case 4:
    case 5:
        return 1;
    case 6:
        SkillAction_587210(pAction, pChar);
        return 0;
    default:
        BSAssertFail();
        return 1;
    }
}

// sub_587210 (action in ecx, character in edx): eax is the skill when it has no 'real'.
INT_PTR SkillAction_587210(CSkillAction* pAction, CGObjChar* pChar)
{
    const CSkillData* pSkill = SkillAction_GetSkill(pAction);
    if (SkillData_Ptr(pSkill, 0x418))
        *(DWORD*)((BYTE*)pChar + 0xC34) = 0;
    const DWORD* pReal = SkillData_Ptr(pSkill, 0x300);
    if (pReal)
    {
        return SkillBlock_59DF20(GObjChar_GetSkillBlock(pChar), pReal[0],
                                 *(DWORD*)(SkillAction_Params(pAction) + 0xC), pReal[1],
                                 pReal[2], 1);
    }
    return (INT_PTR)pSkill;
}

// sub_5872C0 (manager in eax)
CGObjRelation* GObjRelationMgr_NewRelation(CGObjRelationMgr* pMgr)
{
    CGObjRelation* pRelation = CGObjRelation::Create();
    if (!pRelation)
    {
        BSAssertFail();
        return pRelation;
    }
    pRelation->SetOwner(pMgr->m_pOwner);
    pRelation->m_dw10 = 1;
    pMgr->m_set2C.insert(pRelation);
    return pRelation;
}

// sub_5826B0 (manager in eax, relation pushed)
void GObjRelationMgr_ReleaseRelation(CGObjRelationMgr* pMgr, CGObjRelation* pRelation)
{
    if (pRelation->m_dw10 != 1)
    {
        pRelation->Detach(0);
        return;
    }
    ObjObserverSet::iterator it = pMgr->m_set2C.find(pRelation);
    if (it == pMgr->m_set2C.end())
    {
        BSAssertFail();
        return;
    }
    pRelation->Detach(0);
    CGObjRelation::Destroy(&pRelation);
    pMgr->m_set2C.erase(it);
}

// sub_5875D0 (owner in eax, key pushed): the value of the key in the map +4 of the owner, NULL
// without one.
void* SkillOwnerMap_Find(BYTE* pOwner, DWORD dwKey)
{
    std::map<DWORD, void*>& map = *(std::map<DWORD, void*>*)(pOwner + 4);
    std::map<DWORD, void*>::iterator it = map.find(dwKey);
    if (it == map.end())
        return NULL;
    return it->second;
}

// sub_5855F0 (hit in eax, message in esi)
CMsg* SkillResultHit_Write(const BYTE* pHit, CMsg* pMsg)
{
    pMsg->WriteBytes(pHit + 5, 1);
    BYTE byKind = pHit[5] & 0x7F;
    if (byKind == 7)
    {
        DWORD dwValue = pHit[6] | (*(const DWORD*)(pHit + 0x20) << 8);
        pMsg->WriteBytes(&dwValue, 4);
        pMsg->WriteBytes(pHit + 0x1A, 2);
        pMsg->WriteBytes(pHit + 0x1C, 2);
        return pMsg;
    }
    if (!byKind || byKind == 5 || byKind == 4)
    {
        DWORD dwValue = pHit[6] | (*(const DWORD*)(pHit + 0x20) << 8);
        pMsg->WriteBytes(&dwValue, 4);
        pMsg->WriteBytes(pHit + 8, 4);
        if (byKind == 4)
        {
            pMsg->WriteBytes(pHit + 0xC, 2);
            pMsg->WriteBytes(pHit + 0xE, 0xC);
            return pMsg;
        }
    }
    if (byKind == 5)
    {
        pMsg->WriteBytes(pHit + 0xC, 2);
        pMsg->WriteBytes(pHit + 0xE, 0xC);
    }
    return pMsg;
}

// sub_5856D0 (target in eax, message in ecx)
CMsg* SkillResultTarget_Write(BYTE* pTarget, CMsg* pMsg)
{
    pMsg->WriteBytes(pTarget + 8, 4);
    SkillResultList& lst = *(SkillResultList*)(pTarget + 0x58);
    for (SkillResultList::iterator it = lst.begin(); it != lst.end(); ++it)
        SkillResultHit_Write(*it, pMsg);
    return pMsg;
}

// sub_585730 (result in eax, message in ebx)
CMsg* SkillResult_Write(BYTE* pResult, CMsg* pMsg)
{
    SkillResultList& lst = *(SkillResultList*)(pResult + 8);
    BYTE byCount = (BYTE)lst.size();
    pMsg->WriteBytes(pResult + 5, 1);
    pMsg->WriteBytes(&byCount, 1);
    for (SkillResultList::iterator it = lst.begin(); it != lst.end(); ++it)
        SkillResultTarget_Write(*it, pMsg);
    return pMsg;
}

// sub_5862B0 (place in eax, message in esi): the region (+6) and the position (+8, 12 bytes).
CMsg* SkillPlace_Write(const BYTE* pPlace, CMsg* pMsg)
{
    pMsg->WriteBytes(pPlace + 6, 2);
    pMsg->WriteBytes(pPlace + 8, 0xC);
    return pMsg;
}
