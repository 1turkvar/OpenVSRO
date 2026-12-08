# SMCUD-040 · Skill and mastery lists can reuse the previous row's text

- Original SR_UserData.dll (3969a06d), CSkillWindow::ReadSkillList (0x1001A4C0).
- Port JMX_CommonServers/Tools/ServiceManager/Plugins/SR_UserData/SkillWindow.cpp.
- Severity: minor

The buffer is reused when a reference record is absent. The port initializes it on entry and retains reuse after the first row.
