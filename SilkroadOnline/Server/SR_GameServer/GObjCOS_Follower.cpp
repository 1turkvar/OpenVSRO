#include "SR_GameServer/GObjCOS_Follower.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObjPoolT.h"

BS_IMPLEMENT_RUNTIME_CLASS(CGObjCOS_Follower, NULL, NULL,
                           &CGObjCOS_Summoned::classCGObjCOS_Summoned)

// Pool 0xCD3960 (ctor sub_4DA860, dtor sub_4DA930); sub_4D9FE0 is the getter.
GOBJCOS_IMPLEMENT_POOL(CGObjCOS_Follower, GObjPool_New1_2_3_7)

CGObjCOS_Follower::CGObjCOS_Follower()
{
}

CGObjCOS_Follower::~CGObjCOS_Follower()
{
}

void CGObjCOS_Follower::Reset()
{
    CGObjCOS_Summoned::Reset();
}

void CGObjCOS_Follower::Release()
{
    CGObjCOS_Summoned::Release();
}

void CGObjCOS_Follower::WriteToStream(CByteStream* pStream, int nMode)
{
    WriteToStreamWithOwner(pStream, nMode);
}

int CGObjCOS_Follower::DieDefault()
{
    return DieAndNotifyOwner();
}

// The event result is dropped; the body mode change is returned.
int CGObjCOS_Follower::FollowOwner()
{
    if (m_pCmdSource && m_pOwner)
    {
        SendOwnerEvent(3);
        return SetBodyMode(2, 0xFF, 0.0f, 0);
    }
    BSAssertFail();
    return SetLifeState(3, 0xFF, 0.0f);
}
