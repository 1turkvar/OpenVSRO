# SMCCAS-001: CAS writes the shard names to its combo boxes as format strings

- Original: CAS.dll 114f6433 (SMC plugin), 0x10001D30 (`CDirectGMCallWindow::Create`), 0x10007900 (`CGMCallSearchWindow::Create`), 0x1000FAC0 (`CSearchWindow::Create`), through `ComboBox_AddStringFmtWithData` (0x10020BA0)
- Rewrite: `Create` in `JMX_CommonServers/Tools/ServiceManager/Plugins/CAS/DirectGMCallWindow.cpp`, `GMCallSearchWindow.cpp` and `SearchWindow.cpp`
- Severity: crash

## What the original does

The shard combo boxes of the pages "Direct GM Call", "GMCall Search" and "Search Previous" get one item per shard of the console's architecture: the item text is formatted with the shard's name (CERT_SHARD +4) as the format string (like SMCUP-007 and SMCSN-001).

## Effect

A "%" in a shard name gives a wrong item text, or an access violation while the plugin creates its pages (the console takes the plugin down with it).

## Fix

Pass the name as the argument of "%s".
