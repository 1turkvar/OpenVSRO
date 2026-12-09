#include "SockPool.h"

#include "BSNet/NetEngine.h"
#include "BSNet/SockDatagram.h"
#include "BSNet/SockListener.h"
#include "BSNet/SockStream.h"

// Sock_Release_ConnectSockAddr
void CSockStream::ReleaseToConnectPool(IBSNet* pEngine)
{
    Close();
    NetEngine_GetConnectPool(pEngine)->Free(this);
}

// Sock_Release_Listener
void CSockStream::ReleaseToAcceptPool(IBSNet* pEngine)
{
    Close();
    NetEngine_GetAcceptPool(pEngine)->Free(this);
}

// Sock_Release_Pool528
void CSockDatagram::ReleaseToPool(IBSNet* pEngine)
{
    Close();
    NetEngine_GetDatagramPool(pEngine)->Free(this);
}

// Session_CloseSocketByType
void CSockStream::CloseAndRelease(IBSNet* pEngine)
{
    int nRole = m_nRole;
    Close();
    if (nRole == SOCK_ROLE_ACCEPTED)
    {
        if (!NetEngine_GetListener(pEngine)->RepostAcceptForSocket(this))
            NetEngine_GetAcceptPool(pEngine)->Free(this);
    }
    else if (nRole == SOCK_ROLE_CONNECTED)
    {
        NetEngine_GetConnectPool(pEngine)->Free(this);
    }
}
