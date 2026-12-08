# SMCUP-006: SR_UserPunishment leaks a punishment template on an unreadable CSV line

- Original: SR_UserPunishment.dll 79bb1ac6 (SMC plugin), `CPunishmentTemplateList::Load` 0x10001610 (not referenced)
- Rewrite: `CPunishmentTemplateList::Load` in `JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserPunishment/PunishmentTemplateList.cpp`
- Severity: minor (leak, dead code)

## What the original does

The loader allocates the template of a line before it reads the line and its fields; when a read fails the loop ends without freeing it. Nothing calls the loader.

## Effect

None while the loader is unused; a template (0x5C bytes) would leak at the end of the file.

## Fix

Free the template when the line cannot be read.
