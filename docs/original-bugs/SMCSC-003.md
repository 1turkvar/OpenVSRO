# SMCSC-003: a long line of ExceptedMonitoringShard.txt overruns the stack

- Original: ServerControl.dll f847dbbf (SMC plugin), 0x10009650 (called by
  `CArchitectureView::LoadExceptedShards` 0x10009300, at plugin load)
- Rewrite: `ParseExceptedShards` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/ServerControl/ArchitectureView.cpp`
- Severity: low

## What the original does

Every CR LF line of ExceptedMonitoringShard.txt (the shards that never raise an alarm) is copied
with `memcpy` into a 128-byte stack buffer without a length check. The file buffer
(0x10022680) is never freed.

## Effect

A line of 128 bytes or more writes past the buffer: the stack cookie check ends the console, or
the plugin load corrupts the stack. The file contents stay allocated (once per load).

## Fix

Copy at most 127 bytes (or build the std::string from the line directly) and free the file
buffer.
