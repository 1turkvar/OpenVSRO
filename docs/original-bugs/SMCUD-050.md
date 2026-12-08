# SMCUD-050: SR_UserData puts every magic option into every race's option set

- Original: SR_UserData.dll 3969a06d (SMC plugin), the reference data manager's `MakeMagicOptionGroup` 0x10028820
- Rewrite: `CRefDataMgr::MakeMagicOptionGroup` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/RefDataMgr.cpp`
- Severity: minor

## What the original does

For every MagicOptionAssign row it walks the row's 25 option names (`AvailMOpt1..25`) and, for each name, walks every MagicOption row and inserts the ID of every option in service (`Service == 1`) into the set of the row's race. The option name of the slot is never compared with the option's `MOptName128`; the check for the "xxx" end mark is only made on empty names, so it never stops the walk either.

## Effect

The per-race sets (`m_mapMagicOptionGroup`) hold every option in service instead of the options the assign table allows for the race. Nothing in the plugin reads them through a referenced path (`GetMagicOptionGroup` 0x10028770 has no callers), so the effect is a slower start-up (25 x options x assign rows insertions).

## Fix

Insert the option only when its `MOptName128` equals the slot's name, and stop at the first "xxx" slot.
