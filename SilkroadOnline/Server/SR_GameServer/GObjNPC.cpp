#include "SR_GameServer/GObjNPC.h"

#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "SR_GameServer/CmdSrcNet.h"
#include "SR_GameServer/GItemEquip.h"          // ParamBlock_AddSourceValue (sub_59DE70)
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"

// Record 0xADEB54: name 0xAEE418, size 0x1CD8, no factory, base CGObjChar (0xADEB7C).
BS_IMPLEMENT_RUNTIME_CLASS(CGObjNPC, NULL, NULL, &CGObjChar::classCGObjChar)

// ---------------------------------------------------------------------------------------------
// Construction, reset, initialisation, release

CGObjNPC::CGObjNPC()
{
    m_abLifeState[0] = 0;
    m_abLifeState[1] = 0;
    m_abLifeState[2] = 0;
    m_abLifeState[3] = 0;
    m_abLifeState[4] = 0;
    m_abLifeState[5] = 0;
    m_pLifeState = m_abLifeState;
}

CGObjNPC::~CGObjNPC()
{
}

void CGObjNPC::Reset()
{
    CGObjChar::Reset();
    m_byNPCFlags = 0;
    m_bySpecialKind = 0;
}

BOOL CGObjNPC::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                          DWORD dwArg4, DWORD dwArg5)
{
    BOOL bResult = CGObjChar::Initialize(dwWorldLayer, dwGameID, pRecord, dwArg4, dwArg5);
    if (!bResult)
        return bResult;
    return SkillBlock_LearnDefaultSkills(&m_SkillBlock, this) != 0;
}

void CGObjNPC::Release()
{
    m_byNPCFlags = 0;
    m_bySpecialKind = 0;
    m_strName.clear();
    m_abLifeState[0] = 0;
    m_abLifeState[1] = 0;
    m_abLifeState[2] = 0;
    m_abLifeState[3] = 0;
    m_abLifeState[4] = 0;
    m_abLifeState[5] = 0;
    m_mapDamage.clear();
    CGObjChar::Release();
}

// ---------------------------------------------------------------------------------------------
// The spawn stream: name and interactions

BOOL CGObjNPC::SetCharName(const char* pszName)
{
    m_byNPCFlags |= GOBJNPC_FLAG_NAME;
    m_strName.assign(pszName, strlen(pszName));
    // The original returns the string (never NULL).
    return TRUE;
}

int CGObjNPC::AddAvailableInteraction(DWORD dwArg1)
{
    m_byNPCFlags |= GOBJNPC_FLAG_INTERACTION;
    return CGObjChar::AddAvailableInteraction(dwArg1);
}

void CGObjNPC::WriteToStream(CByteStream* pStream, int nMode)
{
    if (nMode != 2)
        BSAssertFail();
    m_pRecord->Write(pStream, nMode);
    WriteStateToStream(pStream, nMode);
    pStream->Write<BYTE>(m_byNPCFlags);
    if (m_byNPCFlags & GOBJNPC_FLAG_NAME)
        pStream->WriteString(m_strName.c_str());
    if (m_byNPCFlags & GOBJNPC_FLAG_INTERACTION)
    {
        pStream->Write<BYTE>((BYTE)m_setInteraction.size());
        for (std::set<BYTE>::const_iterator it = m_setInteraction.begin();
             it != m_setInteraction.end(); ++it)
        {
            pStream->Write<BYTE>(*it);
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Command source, vital info, slot 333

BOOL CGObjNPC::SetCmdSource(CCmdSource* pSource)
{
    BOOL bResult = CGObjChar::SetCmdSource(pSource);
    if (!bResult)
        return bResult;
    if (m_WorldContext.m_wRegionID == 0)            // +0x84
        BSAssertFail();
    CmdSource_Slot15(pSource);
    return TRUE;
}

void CGObjNPC::WriteVitalInfo(BYTE byMode, CMsg* pMsg)
{
    byMode &= 0xFD;
    pMsg->WriteBytes(&byMode, 1);
    BYTE byFlags = byMode;
    if (byFlags & 1)
    {
        DWORD dwHP = (DWORD)GetCurHP();
        pMsg->WriteBytes(&dwHP, 4);
    }
    if (byFlags & 4)
        m_AbnormalStatus.WriteVitalInfo(pMsg);
}

int CGObjNPC::vf333(DWORD dwArg1)
{
    GOBJNPC_INFO333* pOut = (GOBJNPC_INFO333*)dwArg1;
    pOut->f08 = 0.0f;
    pOut->pRefObj = NULL;
    pOut->f0C = 0.0f;
    pOut->by04 = 0;
    pOut->by05 = 0;
    for (int i = 0; i < 9; ++i)
        pOut->adw10[i] = 0;
    pOut->pRefObj = m_pRecord->m_pRefObj;
    return (int)pOut;
}

// ---------------------------------------------------------------------------------------------
// The parameters of the reference object

// The DWORD columns of the reference object go into the parameters as unsigned values.
static inline float RefDword_ToFloat(int nValue)
{
    return (float)(unsigned int)nValue;
}

// The resistance columns that go into the lists of the skill block (index, Resist[] entry):
// the entries 12 and 23 are skipped.
static const int s_anResistIndex[17] =
{
    6, 7, 8, 9, 10, 11, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 24,
};

void CGObjNPC::LoadRefParams(DWORD dwArg1)
{
    // The record's RefObjID column (+0x28) must name its reference object.
    if (*(int*)((BYTE*)m_pRecord + 0x28) != m_pRecord->m_pRefObj->ID)
        BSAssertFail();
    IsVehicle();                                    // the result is not used (as the original)

    m_Param.Set(0, 0, 0, (float)(int)GetCharRecord()->GetLevel());

    RefObjChar* pRef = (RefObjChar*)m_pRecord->m_pRefObj;
    WORD wSpeed1 = pRef ? pRef->Speed1 : 0;
    m_Param.Set(0x17, 0, 0, (float)(int)wSpeed1);
    pRef = (RefObjChar*)m_pRecord->m_pRefObj;
    WORD wSpeed2 = pRef ? pRef->Speed2 : 0;
    m_Param.Set(0x18, 0, 0, (float)(int)wSpeed2);

#define NPC_REF() ((RefObjChar*)m_pRecord->m_pRefObj)
    m_Param.Set(3, 0, 0, RefDword_ToFloat(NPC_REF()->MaxHP));
    m_Param.Set(4, 0, 0, RefDword_ToFloat(NPC_REF()->MaxMP));
    m_Param.Set(5, 0, 0, RefDword_ToFloat(NPC_REF()->PD));
    m_Param.Set(6, 0, 0, RefDword_ToFloat(NPC_REF()->MD));
    m_Param.Set(0x0B, 0, 0, RefDword_ToFloat(NPC_REF()->HR));
    m_Param.Set(0x0C, 0, 0, RefDword_ToFloat(NPC_REF()->CHR));
    m_Param.Set(9, 0, 0, RefDword_ToFloat(NPC_REF()->ER));
    m_Param.Set(0x0A, 0, 0, RefDword_ToFloat(NPC_REF()->BR));
    m_Param.Set(7, 0, 0, RefDword_ToFloat(NPC_REF()->PAR));
    m_Param.Set(8, 0, 0, RefDword_ToFloat(NPC_REF()->MAR));
    m_Param.Set(0x21, 0, 0, 15.0f);
    m_Param.Set(0x1B, 0, 0, RefDword_ToFloat(NPC_REF()->Resist[0]));
    m_Param.Set(0x1C, 0, 0, RefDword_ToFloat(NPC_REF()->Resist[1]));
    m_Param.Set(0x1E, 0, 0, RefDword_ToFloat(NPC_REF()->Resist[2]));
    m_Param.Set(0x1D, 0, 0, RefDword_ToFloat(NPC_REF()->Resist[3]));
    m_Param.Set(0x1F, 0, 0, RefDword_ToFloat(NPC_REF()->Resist[4]));
    m_Param.Set(0x20, 0, 0, RefDword_ToFloat(NPC_REF()->Resist[5]));
    for (int i = 0; i < 17; ++i)
    {
        ParamBlock_AddSourceValue(i, (DWORD)NPC_REF()->Resist[s_anResistIndex[i]], this,
                                  (BYTE*)&m_SkillBlock);
    }
#undef NPC_REF

    if (dwArg1 == 1)
        m_Param.Update();
    m_Param.Set(0x8C, 0, 0, 100.0f);
}

// ---------------------------------------------------------------------------------------------
// Regeneration

void CGObjNPC::RegenerateHPMP()
{
    if (GetLifeState() != 1 || (m_AbnormalStatus.m_dwMask & 0x20))
        return;
    if (GetMotionState() && GetMotionState() != 4)
        return;
    int nHP = 0;
    int nMP = 0;
    if (m_byRegenHP)
        nHP = (int)((double)GetMaxHP() * 0.01600000075995922);
    if (m_byRegenMP)
        nMP = (int)((double)GetMaxMP() * 0.01600000075995922);
    Recover(nHP, nMP, 0x10);
}
