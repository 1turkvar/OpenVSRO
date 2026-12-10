#include "CUIWindowSwitch.h"

CUIWindowSwitch::CUIWindowSwitch()
    : bOldMainPopupTabs(true),
      bOldUnderBar(true),
      bOldQuest(true),
      bOldWorldMap(true),
      bOldItemMall(true),
      bOldGuild(true),
      bOldStallNetwork(true),
      bOldEnchant(true),
      bOldCos(true),
      bDisableTargetMenu(true),
      bOldCombatLog(true),
      bOldExchange(true),
      bOldTooltip(true),
      bOldSkillName(true),
      bOldTarget(true),
      bOldLogin(true)
{
}

CUIWindowSwitch& CUIWindowSwitch::Instance()
{
    static CUIWindowSwitch s_instance;
    return s_instance;
}
