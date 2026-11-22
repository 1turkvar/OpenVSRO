#include "SR_GameServer/RocTop.h"

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "SR_GameServer/GameServerExtern.h"    // MainProcess_SendToShardManager

// sub_64A990
ROC_WORLD_KEY* Manager_D6A9F8_GetWorldKey(ROC_WORLD_KEY* pOut, CManager_D6A9F8* pMgr)
{
    *pOut = *(const ROC_WORLD_KEY*)((BYTE*)pMgr + 4);
    return pOut;
}

// sub_64ABA0
BOOL Manager_D6A9F8_IsCounter18Empty(CManager_D6A9F8* pMgr)
{
    return *(const int*)((BYTE*)pMgr + 0x18) <= 0;
}

// sub_64AC80
LONG RocTop_SendNotice(const std::string& strText)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    if (!pMsg)
        return 0;
    pMsg->SetOpcode(0x7808);
    WORD wInner = 0x300C;
    WORD wKind = 0x0C16;
    pMsg->WriteBytes(&wInner, 2);
    pMsg->WriteBytes(&wKind, 2);
    *pMsg << strText;
    MainProcess_SendToShardManager(pMsg);
    // BUG(GS-1250): MainProcess_SendToShardManager already gave the packet back to the pool
    // when a shard manager session exists; it is released a second time here.
    return g_pBSNet->ReleaseMsg(pMsg);
}
