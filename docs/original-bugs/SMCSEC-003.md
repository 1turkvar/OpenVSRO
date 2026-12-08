# SMCSEC-003: Security reads past the end of a failed account query answer

- Original: Security.dll b9f507c7 (SMC plugin), `CUserSecurityGroupWindow::OnQueryUserAck` 0x10005020
- Rewrite: `CUserSecurityGroupWindow::OnQueryUserAck` in `JMX_CommonServers/Tools/ServiceManager/Plugins/Security/UserSecurityGroupWindow.cpp`
- Severity: crash

## What the original does

The massive answer 0xB400 starts with a result byte; on 2 the plugin reads the error byte and logs "query user fail [%d]", but then keeps reading the row flag as for a successful answer. The division manager's failure answer (`COverlapJob_QueryUser::OnFail`) is only {2, 1}.

## Effect

When `_QueryUser` fails the plugin reads past the end of the massive message: `CMassiveMsg::Read` asserts ("(size_t)m_nCurrentReadMsg < m_MsgList.size()") and then indexes past its part list, which throws out of the console's dispatch. The page also stays disabled, since only the end of the handler enables it again.

## Fix

Return (and enable the page) after logging the failure.
