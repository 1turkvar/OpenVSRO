#include "GameServer/GItemMonsterCapsule.h"

#include <map>
#include <string>

#include "BSLib/BSDebug.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GObjFactory.h"
#include "GameServer/GObjPoolT.h"
#include "GameServer/Transaction.h"

CChunkAllocatorST<CGItemMonsterCapsule> CGItemMonsterCapsule::s_Pool(NULL, 0, 500,
                                                                     "CGItemMonsterCapsule");

// sub_495690 (reference data in eax, code name in edi; the capsule, CGObjPC slots 200 / 204, the
// battle arena and the world events): the skill of the code name (+0x894), NULL without one.
const RefSkill* GameReferenceData_FindSkillByCodeName(CGameReferenceData* pRef,
                                                      const std::string& strCodeName)
{
    typedef std::map<std::string, RefSkill*> RefSkillByCodeNameMap;
    RefSkillByCodeNameMap& map = *(RefSkillByCodeNameMap*)((BYTE*)pRef + 0x894);
    RefSkillByCodeNameMap::iterator it = map.find(strCodeName);
    if (it == map.end())
        return NULL;
    return it->second;
}

// sub_493A10 (GObjFactory_NewObject, TypeID 3-2-2)
CGObj* GObjPool_New3_2_2()
{
    return GObjPool_New(CGItemMonsterCapsule::s_Pool);
}

// CGItemMonsterCapsule::vf213 (0x493A50)
void CGItemMonsterCapsule::vf213(CGObj** ppObj)
{
    GObjPool_Delete(s_Pool, ppObj, "CGItemMonsterCapsule");
}

// CGItemMonsterCapsule::vf214 (0x493B70)
void CGItemMonsterCapsule::Release()
{
    CGItem::Release();
}

// CGItemMonsterCapsule::vf216 (0x493B80)
CGObj* CGItemMonsterCapsule::CloneItem(const DWORD* pdwPlace)
{
    return CGObj::CloneItem(pdwPlace);
}

// CGItemMonsterCapsule::vf294 (0x493B60)
void CGItemMonsterCapsule::WriteToStream(CByteStream* pStream, int nMode)
{
    CGItem::WriteToStream(pStream, nMode);
}

// CGItemMonsterCapsule::vf306 (0x493B90): as CGItemCOSSummoner's slot for TypeID3 2; on success
// *pdwResult is 0.
WORD CGItemMonsterCapsule::vf306(DWORD* pdwResult, int nArg2, int nArg3)
{
    if (*pdwResult != 1)
        *pdwResult = 1;
    if (!m_pOwner || !GObj_Cast(m_pOwner)->IsPC())
        return 2;
    WORD wResult = 0x183E;
    WORD wTypeID;
    if (((*GetTID(&wTypeID) >> 7) & 0xF) == 2)
        vf307(nArg2, &wResult, nArg3);
    else
        BSAssertFail();
    if (wResult == 1)
        *pdwResult = 0;
    return wResult;
}

// CGItemMonsterCapsule::vf307 (0x493C30): 2 for an owner in body mode 4, without a skill code
// name (first parameter of the reference item) or item Data, or an unknown skill; the skill on
// the owner (with the item serial and Data), 5 when that fails, otherwise 1.
void CGItemMonsterCapsule::vf307(int nArg1, WORD* pwResult, int nArg3)
{
    if (GObj_Cast(m_pOwner)->GetBodyMode() == 4)
    {
        *pwResult = 2;
        return;
    }

    std::string strCode(((const RefObjItem*)m_pRecord->m_pRefObj)->Params[0].Desc, 0,
                        std::string::npos);
    if (GetItemRecord()->Data == 0 || strCode.size() == 0)
    {
        *pwResult = 2;
        return;
    }
    if (!g_pGameReferenceData)
        BSAssertFail();
    const RefSkill* pSkill = GameReferenceData_FindSkillByCodeName(g_pGameReferenceData, strCode);
    if (!pSkill)
    {
        *pwResult = 2;
        return;
    }
    int nData = GetItemRecord()->Data;
    __int64 nSerial = vf319();
    if (!GObjChar_59B8D0((BYTE*)m_pOwner + 0xA30, pSkill, (int)nSerial, (int)(nSerial >> 32),
                         nData))
    {
        *pwResult = 5;
        return;
    }
    void* pC1C = *(void**)((BYTE*)m_pOwner + 0xC1C);
    if (pC1C)
        GObjPCSkillC1C_59EFF0(pC1C, 0);
    *pwResult = 1;
}
