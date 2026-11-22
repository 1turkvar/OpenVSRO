#include "SR_GameServer/GameTriggerCommon.h"
#include "SR_GameServer/GameTriggerAction.h"

#include <stdlib.h>

#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"

// ---------------------------------------------------------------------------------------------
// CGameTriggerCommon

// sub_67D100
CGameTriggerCommon::CGameTriggerCommon()
    : m_dw3C(0)
{
    CGameTriggerCommon::Clear();
}
