#include "GameServer/AQBase.h"

#include "GameServer/MainProcess.h"

void AQ_Base::InitOwner()
{
    Init(GetSingleton_CMainProcess()->GetMainTask());
}
