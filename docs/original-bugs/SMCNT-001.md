# SMCNT-001: Notice frees only the article of the selected row when it empties the list

- Original: Notice.dll ebb11a47 (SMC plugin), `CMainWindow` 0x10001A90 (called by the query
  answer 0xB206, 0x10001420, and by `CNotice::Destroy` 0x10003DB0 through 0x10001330)
- Rewrite: `CMainWindow::ClearArticles` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/Notice/MainWindow.cpp`
- Severity: minor (leak)

## What the original does

Every row of the article list carries a `NOTICE_ARTICLE` (0x50 bytes, `operator new`) as its
item data. Before it fills the list with a new query answer, the window walks the rows with
`LVM_GETNEXTITEM` and the flag `LVNI_SELECTED` (2) instead of `LVNI_ALL`, frees the article of
each row it visits and then deletes all rows (`LVM_DELETEALLITEMS`). The walk visits only the
selected row (the list has single selection), or none.

## Effect

Every query leaks the articles of all the rows that were not selected (about 80 bytes plus the
subject and article texts per row). The console runs for a long time and each "Query", add,
edit or delete repeats it, but the amounts are small.

## Fix

Walk the rows with `LVNI_ALL` (or by index up to `LVM_GETITEMCOUNT`).
