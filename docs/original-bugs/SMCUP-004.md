# SMCUP-004: SR_UserPunishment leaks a mail template on a parsing error

- Original: SR_UserPunishment.dll 79bb1ac6 (SMC plugin), `CPunishmentMail::Load` 0x10006FB0
- Rewrite: `CPunishmentMail::Load` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserPunishment/PunishmentMail.cpp`
- Severity: minor (leak)

## What the original does

Each template of the block `Email_Template` of SMC_Punishment.cfg is allocated before its own block is read. A parsing error inside it (no "{", a "subject" or "text" without a value, a text file that cannot be read) jumps to the error path, which frees the templates already in the list but not this one.

## Effect

One template (0x54 bytes and its strings) leaks once per load of a broken file.

## Fix

Free the template on the error path.
