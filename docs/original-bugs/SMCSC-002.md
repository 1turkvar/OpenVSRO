# SMCSC-002: the suspected user request reuses a released message

- Original: ServerControl.dll f847dbbf (SMC plugin), `CArchitectureView` 0x10008F40
- Rewrite: `CArchitectureView::SuspectedUser` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/ServerControl/ArchitectureView.cpp`
- Severity: medium

## What the original does

"Register / Unregister Suspected User" builds one 0x4014 message (the command and the JIDs of
SuspectedUserJID.txt) and, for every shard whose manager is in standby or operating, passes the
same message to `ISMNet::SendMsgToShardManager`, which relays it (0x7203) and **releases** it.
On the error paths it releases the message and then reads its opcode for the log, and when the
shard manager body is unknown it logs `pManager->wID` of the NULL body.

## Effect

- With two or more running shards, the second and later shards get a message that is back in the
  console's message pool (stale or someone else's data; a double release).
- "[ %d ]ServerBody is NULL" is an access violation in the console (the plugin runs in its
  process).
- When no shard manager is running the message is never released (a leak per click).

## Fix

Build the message per shard (or copy it before each send), log the opcode before releasing, log
`pShard->wManagerID` instead of the NULL body, and release the message when nothing was sent.
