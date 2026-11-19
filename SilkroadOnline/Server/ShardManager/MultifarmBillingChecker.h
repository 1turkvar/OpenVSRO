#pragma once

#include "ServerFramework/ServerProcess.h"

// The task that watches the billing server of a multi-farm shard (task
// SHARD_TASK_MULTIFARM_BILLING, runtime class 0x781c18). The construction, the runtime class and
// the destructor (0x41c640 .. 0x41c6d0) belong to the owner of the class (declared here).
class CMultifarmBillingServerActivatedChecker : public ServerFramework::CServerProcessBase
{
public:
    CMultifarmBillingServerActivatedChecker();
    virtual ~CMultifarmBillingServerActivatedChecker();                         // 1

    // vf03 (0x41c720): asks the billing web every 60 s; a dead billing server stops the
    // process on purpose (write to address 0).
    virtual DWORD Run(volatile LONG* pbStop, int nIndex);                      // 3
};
