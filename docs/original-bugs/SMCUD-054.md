# SMCUD-054: SR_UserData leaks the read buffer of an empty reference text

- Original: SR_UserData.dll 3969a06d (SMC plugin), the text file reader 0x10040290
- Rewrite: `RefText_LoadFile` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/CRefDataParser.cpp`
- Severity: minor

## What the original does

The file is read into a buffer of its size and converted from UTF-16 to the ANSI code page. When the conversion gives no characters (an empty file or one with only the byte order mark) the function returns NULL without freeing the UTF-16 buffer.

## Effect

A small leak per empty reference file at start-up (the load then fails as a missing file).

## Fix

Free the buffer before returning NULL.

## Port status

The port releases the file buffer on failure.
