# SMCUS-001: UserStatistics draws the legend texts as format strings

- Original: UserStatistics.dll e94c72d6 (SMC plugin), `CMainWindow::DrawLegend` 0x10002150
  (call of `Gdi_TextOutf` 0x10005F20 at 0x10002486)
- Rewrite: `CMainWindow::DrawLegend` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/UserStatistics/MainWindow.cpp`
- Severity: crash

## What the original does

For every graph the legend formats "(%d)%s" (value and name, with "Detail_Statistics") or "%s"
(name) into a buffer and then draws that buffer with `Gdi_TextOutf(hDC, x, y, 0, text)`, i.e. the
text is the format and no argument follows. The names are the division name and the shard names
of the console's architecture.

## Effect

A "%" in a division or shard name (a shard renamed to "50%off", for example) is formatted with
garbage arguments on every repaint of the tab (once a second): wrong text, or an access
violation for "%s" that takes the console down.

## Fix

Draw the buffer as the argument of "%s".
