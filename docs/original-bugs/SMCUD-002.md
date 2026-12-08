# SMCUD-002: the USER page leaves "Query By NickName" disabled after a query

- Original: SR_UserData.dll 3969a06d (SMC plugin), `CUserWindow::EnableQuery` 0x1001CF20 (the
  queries 0x1001C850, 0x1001C9B0, 0x1001CB30 and "Clear" 0x1001D650)
- Rewrite: `CUserWindow::EnableQuery` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/UserWindow.cpp`
- Severity: minor

## What the original does

Each of the three queries ("Query By CharName" 1049, "Query By UserID" 1051, "Query By
NickName" 1052) disables the three buttons. `EnableQuery`, called for every answer 0x8008 and
for every failed request (the error of 0x8008, 0xB203), enables only 1049 and 1051.

## Effect

After the first query the nickname button stays disabled until "Clear" is pressed.

## Fix

Enable 1052 in `EnableQuery` too.
