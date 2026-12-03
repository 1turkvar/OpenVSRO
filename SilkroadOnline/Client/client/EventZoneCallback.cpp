#include "NavMesh_new/RegionManagerBody.h"   // SNavCallBack (winsock2.h before windows.h)
#include "EventZoneCallback.h"
#include "BSLib/PoolStl.h"                  // LSet, LMap
#include "Data/RefShopLookups.h"            // g_GlobalDataManager (FindRecordAt1364 0x9383E0)
#include "SEventZoneRuleView.h"
#include "CICUser.h"                        // the local character's event team

// The event zones currently entered (CIEventRuntimeObj::OnLeave 0x5356F0 erases its zone id).
extern LSet<DWORD>::Type g_setActiveEventZones;         // 0x00EE77CC
// Per-zone state values (filled by a CNetProcessIn packet handler, 0x871D50); 0 = enterable.
extern LMap<DWORD, DWORD>::Type g_mapEventZoneState;    // 0x00EE75C4
extern CICharactor* g_pLocalPlayer;                     // 0x00EEF5EC

// Stage-condition checks of a zone (free; 1 when the zone has no conditions or all of them hold).
extern BOOL AllStageConditionsMetA(DWORD dwZoneId);    // 0x531750
extern BOOL AllStageConditionsMetB(DWORD dwZoneId);    // 0x5317F0

namespace
{
    // 0x5356B0 (lib:stl SetContainsKey): the zone is in g_setActiveEventZones.
    bool IsActiveEventZone(DWORD dwZoneId)
    {
        return g_setActiveEventZones.find(dwZoneId) != g_setActiveEventZones.end();
    }

    // 0x4F87B0 (lib:stl MapGetOrZero, on g_mapEventZoneState): the zone's state, 0 when it has none.
    DWORD GetEventZoneState(DWORD dwZoneId)
    {
        LMap<DWORD, DWORD>::Type::const_iterator it = g_mapEventZoneState.find(dwZoneId);
        return it == g_mapEventZoneState.end() ? 0 : it->second;
    }
}

// 0x9E01C0
int __cdecl OnEventZoneObject(void* pZone, DWORD dwFlags, void* pObj)
{
    const SNavCallBack* pEventZone = static_cast<const SNavCallBack*>(pZone);
    DWORD dwZoneId = pEventZone->m_dwZoneID;

    if (IsActiveEventZone(dwZoneId))
        return 1;
    if (!(dwFlags & 1))
        return 0;

    // In a team event (the local character's team byte) the zone state alone decides.
    if (g_pLocalPlayer && static_cast<CICUser*>(g_pLocalPlayer)->m_byEventTeam != 0xFF)
        return GetEventZoneState(dwZoneId) == 0;

    // BUG(CL-1020): the rule map is keyed by a BYTE, so only the low byte of the zone id is looked up.
    SEventZoneRuleView* pRule = g_GlobalDataManager.FindRecordAt1364((BYTE)dwZoneId);
    if (!pRule)
        return 0;

    switch (pRule->nEntryRule)
    {
    case SEventZoneRuleView::RULE_CLOSED:
        return 0;
    case SEventZoneRuleView::RULE_OPEN:
        return 1;
    case SEventZoneRuleView::RULE_CONDITION_A:
        if (AllStageConditionsMetA(dwZoneId))
            return 0;
        break;
    case SEventZoneRuleView::RULE_CONDITION_AB:
        if (AllStageConditionsMetA(dwZoneId) || AllStageConditionsMetB(dwZoneId))
            return 0;
        break;
    default:
        break;
    }
    // Every other case asks the active-zone set again (already known to miss above).
    return IsActiveEventZone(dwZoneId);
}
