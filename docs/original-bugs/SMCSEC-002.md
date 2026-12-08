# SMCSEC-002: Security takes the name of an unknown security group from NULL + 1

- Original: Security.dll b9f507c7 (SMC plugin), `CSecurityDescriptionWindow::OnDescriptionMenu` 0x10001C80 (refused delete), `CUserSecurityGroupWindow::OnQueryUserAck` 0x10005020, `CUserSecurityGroupWindow::OnCopy` 0x100057A0, `CUserPropertyDlg::OnInitDialog` 0x10003EE0
- Rewrite: `GroupName` and `CUserSecurityGroupWindow::OnQueryUserAck` / `OnCopy` in `JMX_CommonServers/Tools/ServiceManager/Plugins/Security/UserSecurityGroupWindow.cpp`, `CSecurityDescriptionWindow::OnDescriptionMenu` in `JMX_CommonServers/Tools/ServiceManager/Plugins/Security/SecurityDescriptionWindow.cpp`, `SelectGroup` in `JMX_CommonServers/Tools/ServiceManager/Plugins/Security/UserPropertyDlg.cpp`
- Severity: crash

## What the original does

The group name is always read as `ISMServerArchitecture::FindSecurityGroup(byGroupID) + 1` without checking the result: for the primary and the content group of every queried account (list cells and clipboard text), for the groups selected when the "User Property" dialog edits an account, and for the group named in "cannot delete security description : description is assigned by security group [...]".

## Effect

An account whose security group the console does not know (a group deleted by hand in the division DB, or an assignment row left for it) makes the plugin read the string at address 1: the console goes down when the accounts are queried or copied, when such an account is edited, or when a description assigned to such a group is deleted.

## Fix

Show an empty text (or the ID) when the group is not found.
