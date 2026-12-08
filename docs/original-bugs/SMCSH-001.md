# SMCSH-001: The 2010 tab window of SR_Scheduler creates a new memory DC and bitmap on every layout

- Original: SR_Scheduler.dll 688981b4 (SMC plugin), `CTabWindow::LayoutTabs` 0x1000F210 (the 2010 tab window)
- Rewrite: `CTabWindow::LayoutTabs` in `JMX_CommonServers/Tools/ServiceManager/Plugins/Common/TabWindow2010.cpp`
- Severity: minor

## What the original does

Every layout of the tabs (adding a tab, every WM_SIZE of the tab window, every click on a header) measures the headers and then stores a new `CreateCompatibleDC` and a new `CreateCompatibleBitmap` of the strip height in `m_hMemDC` / `m_hMemBitmap`, without deleting the previous ones (the console's 2008 tab window makes them once, in `Create`).

## Effect

Two GDI objects are lost per layout. Resizing the console window or switching tabs for a long time approaches the per-process GDI limit (10 000): drawing starts failing in the whole console.

## Fix

Delete the previous bitmap and DC (after deselecting the bitmap) before making the new ones, or make them only when the number of rows changes.
