#include "SR_GameServer/GObjCOS_Captured.h"

#include <string>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "ServerCommon/ByteStream.h"
#include "SR_GameServer/GObjPoolT.h"

BS_IMPLEMENT_RUNTIME_CLASS(CGObjCOS_Captured, NULL, NULL,
                           &CGObjCOS_Summoned::classCGObjCOS_Summoned)

// Pool 0xCD3900 (ctor sub_4DA630, dtor sub_4DA700); sub_4D9C90 is the getter.
GOBJCOS_IMPLEMENT_POOL(CGObjCOS_Captured, GObjPool_New1_2_3_6)

CGObjCOS_Captured::CGObjCOS_Captured()
{
}

CGObjCOS_Captured::~CGObjCOS_Captured()
{
}

void CGObjCOS_Captured::Reset()
{
    CGObjCOS_Summoned::Reset();
}

void CGObjCOS_Captured::Release()
{
    CGObjCOS_Summoned::Release();
}

// Mode 1 as the other summoned classes; else CGObjNPC's and the name of the owner ("Unknown"
// without one). The owner's game ID (0 without) follows in both modes.
void CGObjCOS_Captured::WriteToStream(CByteStream* pStream, int nMode)
{
    if (nMode == 1)
    {
        WriteRecordAndInventory(pStream);
    }
    else
    {
        CGObjNPC::WriteToStream(pStream, nMode);
        std::string strName;
        strName.assign("Unknown", 7);
        if (m_pOwner)
        {
            const char* pszName = GetOwnerName();                   // sub_4D1C90
            strName.assign(pszName, strlen(pszName));
        }
        pStream->WriteString(strName.c_str());
    }
    DWORD dwOwnerID = 0;
    if (m_pOwner)
        dwOwnerID = GObj_Cast(m_pOwner)->m_dwGameID;
    pStream->Write<DWORD>(dwOwnerID);
}

int CGObjCOS_Captured::FollowOwner()
{
    if (m_pCmdSource && m_pOwner)
        return SendOwnerEvent(3);
    BSAssertFail();
    return SetLifeState(3, 0xFF, 0.0f);
}
