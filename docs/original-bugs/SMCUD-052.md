# SMCUD-052: SR_UserData pages crash when a reference file is missing

- Original: SR_UserData.dll 3969a06d (SMC plugin), `GetRefDataMgr` 0x1000A4C0 and `Load` 0x10028070; its callers in the ITEM, GUILD ITEM, QUEST, PET, SKILL & MASTERY, Siege Fortress pages and the child item option window
- Rewrite: `GetRefDataMgr` and `CRefDataMgr::Load` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/RefDataMgr.cpp`
- Severity: crash

## What the original does

`Load` reads the thirteen `SR_GameRefData\*.txt` files and returns false if any one of them fails (missing file, a row it cannot read, a part file of an index). `GetRefDataMgr` then logs "failed to initialize reference data !!!", deletes the manager and returns NULL; the next call starts again. The pages use the returned pointer directly (`GetRefDataMgr()->m_mapItem.find(...)`, `->GetText(...)`) without checking it.

## Effect

With any reference file missing or broken next to the console, opening the plugin loads everything again on every page update and the first result that needs a name (an item list, a quest, a skill, the fortress combo) dereferences NULL and takes the console down.

## Fix

Check the pointer in the pages, or keep the data that did load.

## Port status

The port checks the reference manager before looking up records.
