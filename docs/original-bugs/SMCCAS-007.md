# SMCCAS-007: CAS shows the texts of an earlier search for an item found again

- Original: CAS.dll 114f6433 (SMC plugin), 0x10010B60 (`CSearchWindow::OnSearchAck`, 0xB419) and 0x100082C0 (`CGMCallSearchWindow::OnSearchAck`, 0xB41B)
- Rewrite: `OnSearchAck` in `JMX_CommonServers/Tools/ServiceManager/Plugins/CAS/SearchWindow.cpp` and `GMCallSearchWindow.cpp`
- Severity: wrong

## What the original does

A search result empties the list but not the page's map of items (or chats), and adds each result to the map with `insert`, which keeps an entry already there. Only "Clear" empties the map.

## Effect

An item (or chat) that a later search finds again, with changed texts (a new answer, memo or chat), shows the texts of the first search when its row is clicked; the row itself shows the new values.

## Fix

Empty the map with the list, or overwrite the entry.
