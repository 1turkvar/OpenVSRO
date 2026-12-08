# SMCSEC-004: Security's password change clears the account's name and organization

- Original: Security.dll b9f507c7 (SMC plugin), `CUserPropertyDlg::OnOK` 0x10004270
- Rewrite: `CopyMD5` and `CUserPropertyDlg::OnOK` in `JMX_CommonServers/Tools/ServiceManager/Plugins/Security/UserPropertyDlg.cpp`
- Severity: wrong

## What the original does

The MD5 hex digits of the password and of the SS numbers (32 characters) are copied into the 32-byte fields of the account with `strncpy_s(field, 33, digest, _TRUNCATE)`, so the terminator lands in the first byte of the next field: the password's in `szName`, the second SS number's in `szOrganization`. When the account is added both fields are filled again afterwards; "ChangePassword User" (mode 2) does not refill them and sends the record as it is (0x7403).

## Effect

Changing an account's password sends an empty name and organization: the division manager passes them empty to `_EditUser`, which can overwrite the stored ones. The account row in the list (the same record, edited in place) keeps showing the old texts until the next query.

## Fix

Copy 32 characters (memcpy) as the division manager does, or refill the name and the organization in every mode.
