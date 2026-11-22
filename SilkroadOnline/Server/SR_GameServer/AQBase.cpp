#include "SR_GameServer/AQBase.h"

#include "SR_GameServer/MainProcess.h"

void AQ_Base::InitOwner()
{
    Init(GetSingleton_CMainProcess()->GetMainTask());
}
