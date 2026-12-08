# SMCSC-001: ServerControl draws and lists texts as format strings

- Original: ServerControl.dll f847dbbf (SMC plugin): `CAlarmWindow` 0x10001660 (alarm list
  rows) and 0x10001940 (custom draw of the list), `CArchitectureView` 0x10005370 / 0x10005500 /
  0x10005700 (figure titles)
- Rewrite: `CAlarmWindow::InsertAlarmItem`, `CAlarmWindow::OnNotify`,
  `CArchitectureView::DrawDivisionFigure` / `DrawShardFigure` / `DrawMachineFigure` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/ServerControl/`
- Severity: low

## What the original does

- The alarm list sets the Module, Description and Time cells with the text itself as the format
  of its formatting helper (`SetItemTextF(list, item, column, text)`), and the custom draw of the
  list draws every cell with the cell text as the format of `Gdi_TextOutf`.
- The figures draw their title ("^3Shard[^0<id>^3][^0<name>^3]", ...) as the format of
  `Gdi_TextOutColoredf`.

## Effect

A "%" in a module, shard, division or description text (a shard renamed to "50%off", for
example) is formatted with garbage arguments: wrong text, or an access violation for "%s".

## Fix

Pass the texts as arguments of "%s".
