#include "SR_GameServer/GameNet.h"

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/ByteStream.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/MainProcess.h"

// sub_430990 (packet in esi): eax is the result of ReleaseMsg, of the last LogPrintf, or that
// result with the write position in ax when the packet is only marked read.
int MainProcess_SendToShardManager(CMsg* pMsg)
{
    int nResult;
    if (pMsg)
    {
        if (g_dwShardManagerSession)
        {
            g_pBSNet->SendMsg(g_dwShardManagerSession, pMsg);
            return g_pBSNet->ReleaseMsg(pMsg);
        }
    }
    else
    {
        nResult = LogPrintf(0x2000000, "Trying to send shardmanager NULL message");
        if (g_dwShardManagerSession)
            return nResult;
    }
    nResult = LogPrintf(0x2000000, "Trying to send msg invalid shardmanager session");
    // BUG(GS-120): the packet is marked read but never given back to the pool.
    if (pMsg)
    {
        pMsg->SkipRemaining();
        nResult = (nResult & ~0xFFFF) | pMsg->GetWritePos();
    }
    return nResult;
}

CMsg* GameMsg_Alloc(WORD wOpcode)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(wOpcode);
    return pMsg;
}

void GObjPC_SendBufferSplit(const GAME_DATA_BUFFER* pBuffer, CGObjPC* pPC, WORD wOpcode)
{
    int nLeft = pBuffer->nSize;
    int nOffset = 0;
    while (nLeft > 0)
    {
        CMsg* pMsg = GObjPC_AllocClientMsg(pPC, wOpcode);
        if ((int)pMsg->m_wWritePos > pMsg->m_nCapacity)
            BSAssertFail();
        WORD wChunk = (WORD)nLeft;
        WORD wRoom = (WORD)((WORD)pMsg->m_nCapacity - pMsg->m_wWritePos - 0x20);
        if ((int)wRoom <= nLeft)
            wChunk = wRoom;
        if (nOffset < 0 || nOffset >= pBuffer->nCapacity)
            BSAssertFail();
        pMsg->WriteBytes(pBuffer->pData + nOffset, wChunk);
        GObjPC_SendClientMsg(pPC, pMsg);
        nLeft -= wChunk;
        nOffset += wChunk;
    }
}

// sub_436EE0
CByteStream* ByteStream_WriteStdString(CByteStream* pStream, const std::string& str)
{
    const char* psz = str.c_str();
    WORD wLength = (WORD)lstrlenA(psz);
    pStream->Write<WORD>(wLength);
    if (wLength)
        pStream->WriteBytes(psz, wLength);
    return pStream;
}
