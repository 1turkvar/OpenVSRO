# SMCSEC-001: Security writes security and account texts into its lists as format strings

- Original: Security.dll b9f507c7 (SMC plugin), `CSecurityDescriptionWindow` row helpers 0x10001990, 0x10001A00 and 0x10001A70, `CUserSecurityGroupWindow::OnQueryUserAck` 0x10005020 and `CUserPropertyDlg::OnInitDialog` 0x10003EE0 (cell helper 0x10012130, combo helper 0x100127C0)
- Rewrite: `CSecurityDescriptionWindow::AddDescriptionRow`, `AddGroupRow`, `AddAssignRow` in `JMX_CommonServers/Tools/ServiceManager/Plugins/Security/SecurityDescriptionWindow.cpp`, `CUserSecurityGroupWindow::OnQueryUserAck` in `JMX_CommonServers/Tools/ServiceManager/Plugins/Security/UserSecurityGroupWindow.cpp`, `CUserPropertyDlg::OnInitDialog` in `JMX_CommonServers/Tools/ServiceManager/Plugins/Security/UserPropertyDlg.cpp`
- Severity: crash

## What the original does

The list cell helper `ListView_SetItemTextF(list, item, column, format, ...)` gets, as the format and without arguments, the name and the description of every security description and security group, the name of every assigned description, and the user ID, name, organization and role of every console account. The two group combo boxes of the "User Property" dialog get the group names as the format of `ComboBox_AddStringFmtWithData`.

## Effect

A "%" in any of those texts (typed by an operator into the division DB) is formatted with garbage arguments: wrong text, or an access violation for "%s" that takes the console down when the page is built, refreshed (0x3306) or the accounts are queried.

## Fix

Pass the texts as the argument of "%s".
