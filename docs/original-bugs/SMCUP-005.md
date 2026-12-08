# SMCUP-005: SR_UserPunishment scans past the end of the mail text after a shortening replacement

- Original: SR_UserPunishment.dll 79bb1ac6 (SMC plugin), 0x100075C0 (called by `CPunishmentMail::Send` 0x10007690)
- Rewrite: `CPunishmentMail::ReplaceAll` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserPunishment/PunishmentMail.cpp`
- Severity: wrong

## What the original does

The replacement of <!USERID>, <!BLOCK_START_TIME> and <!BLOCK_END_TIME> in the 50 KB mail buffer keeps the end of the text it had before the first replacement and goes on, string after string, until it passes that end.

## Effect

When a replacement makes the text shorter (a user ID shorter than "<!USERID>"), the scan continues behind the new terminator, in the old tail of the buffer, and may replace fields there; that text is not sent, so the visible effect is only wasted work. With other buffers the same code could write past the text.

## Fix

Recompute the end after each replacement, or stop at the terminator.
