# SMCCAS-006: CAS shows the GM name of a GM statistics row without a terminator

- Original: CAS.dll 114f6433 (SMC plugin), 0x10011980 (`CStatisticsWindow::OnStatisticsAck`, 0xB41A "By GM" / "By GM Process")
- Rewrite: `CStatisticsWindow::OnStatisticsAck` in `JMX_CommonServers/Tools/ServiceManager/Plugins/CAS/StatisticsWindow.cpp`
- Severity: wrong

## What the original does

Each row is read raw (40 bytes: a 20-character GM name and five counters) and the name is written to the list with "%s".

## Effect

A name of 20 characters has no terminator in the row: the cell shows the name followed by the bytes of the counters (and whatever follows the row on the stack up to a zero).

## Fix

Copy the name into a 21-character buffer, or format it with "%.20s".
