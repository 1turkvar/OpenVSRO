#include "SR_GameServer/GObjCOS_Assaulter.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObjPC.h"              // TypeID_Is1_2_3_8
#include "SR_GameServer/GObjPoolT.h"

BS_IMPLEMENT_RUNTIME_CLASS(CGObjCOS_Assaulter, NULL, NULL,
                           &CGObjCOS_Summoned::classCGObjCOS_Summoned)

// Pool 0xCD39C0 (ctor sub_4DAA90, dtor sub_4DAB60); sub_4DA230 is the getter.
GOBJCOS_IMPLEMENT_POOL(CGObjCOS_Assaulter, GObjPool_New1_2_3_8)

CGObjCOS_Assaulter::CGObjCOS_Assaulter()
{
}

CGObjCOS_Assaulter::~CGObjCOS_Assaulter()
{
}

void CGObjCOS_Assaulter::Reset()
{
    CGObjCOS_Summoned::Reset();
}

void CGObjCOS_Assaulter::Release()
{
    CGObjCOS_Summoned::Release();
}

void CGObjCOS_Assaulter::WriteToStream(CByteStream* pStream, int nMode)
{
    WriteToStreamWithOwner(pStream, nMode);
}

int CGObjCOS_Assaulter::DieDefault()
{
    return DieAndNotifyOwner();
}

// An enemy of the COS slot that is not another assaulter (1-2-3-8) whose command source is of
// kind 9.
int CGObjCOS_Assaulter::IsEnemyDefault(DWORD dwArg1)
{
    if (!CGObjCOS::IsEnemyDefault(dwArg1))
        return 0;
    CGObjChar* pTarget = (CGObjChar*)dwArg1;
    WORD wTypeID;
    if (TypeID_Is1_2_3_8(pTarget->GetTID(&wTypeID)) == 1 &&
        CmdSource_GetKind(pTarget->m_pCmdSource) == 9)
        return 0;
    return 1;
}
