# SMCUD-053: SR_UserData reads past the end of a reference text without a final CR LF

- Original: SR_UserData.dll 3969a06d (SMC plugin), `CLineParser::ReadLine` 0x10025D90 and the field reader 0x100404A0
- Rewrite: `CLineParser::ReadLine` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/CLineParser.cpp`, `RefText_NextField` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/CRefDataParser.cpp`
- Severity: crash

## What the original does

Both readers look for the CR LF that ends the line (and the field reader also for a tab) without stopping at the terminating NUL of the text. The line reader also copies the line into a 1 MB buffer without checking its length.

## Effect

A reference file whose last line does not end in CR LF (or whose last field has neither tab nor CR LF) is read, and copied, past the end of its buffer: garbage fields or an access violation at start-up. A line longer than 1 MB overflows the line buffer.

## Fix

Stop at the NUL and bound the copy by the buffer size.

## Port status

The port bounds reference text scanning and copying.
