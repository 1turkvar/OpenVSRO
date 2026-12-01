# Temple gate world-name hotfix

## Symptom and root cause

Temple opening logs could contain corrupt or empty names, including `[PEMPPEMP] And [PEMPPEMP] Temple gate is now Opened!!`, `[] And [] Temple gate is now Opened!!`, or `[PEMPPEMP]  Temple gate is now Opened!!`.

The code treated reference row `+0x08` as the base of a `std::string`. `RefGameWorld::WorldCodeName128` actually starts at row `+0x04`. With the original compiler's string layout, the text pointer/inline buffer is at row `+0x08` and capacity at `+0x1C`. Starting the string object four bytes late reads unrelated fields and can cause invalid memory access as well as a corrupt message. This establishes the layout defect; it does not attribute every historical `CGame::ProcessMessage()` exception to it.

## Changes and coverage

- `GameSJ_TempleOfSelkisAndNeithGate.cpp`: `GameSJ_OpenTempleGates()` reads both names through the declared `RefGameWorld::WorldCodeName128` member. Selkis/Neith and Anubis/Isis both call this shared helper.
- `GameSJ_TempleOfHaroerisGate.cpp`: the separate scheduled `OpenGates()` path uses the same typed field. Despite the class name, this job is registered for `SCHEDULE_DEF_EGYPT_TEMPLE_HAROERIS_AND_SETH`, so the correction includes that schedule's opening message.
- `Game.cpp`: the shared `TempleWorldName()` helper used by manual `0x3CDE` temple opening/closing now reads the same typed field. This also restores the original world-name comparisons that select the Haroeris and paired-temple packet branches. No packet fields or branch logic were rewritten.
- `RefRecords.h`: adds `C_ASSERT(FIELD_OFFSET(RefGameWorld, WorldCodeName128) == 0x04)` to detect incompatible record layouts during compilation. The three consumers explicitly include this record declaration.

The messages retain the configured world code names and their original formatting. The Haroeris/Seth scheduled path logs one world name; this repair does not invent a second Seth label. The Haroeris wave spawner's `Temple_Of_Seth_Create_Msg` trigger, `0x7CE6` request, and subsequent `0xBCE6` Seth portal creation are unchanged. The separate `GameMsg_BCE6_TempleTeleport()` handler does not use this name helper or print the affected opening message.

Schedules, world/layer selection, gates, spawn parameters, notices, and eligibility checks retain their original logic. No database rows or schedule configuration were changed. This hotfix does not repair unrelated uses of raw world-reference offsets elsewhere in the server.

## Original GameServer verification

The original `SR_GameServer.exe`, SHA-256 `1FE778209F485870F420D81B936540DE5814CACC24A044C0B33E7AFCFDD43707`, was inspected in place with Ghidra, without copying or running it.

| Original function | Evidence |
| --- | --- |
| Selkis/Neith opening, `0x0067A820` | `0x0067AF1B` reads capacity at row `+0x1C`; `0x0067AF20` / `0x0067AF25` select text at `+0x08`. |
| Anubis/Isis opening, `0x0067B7E0` | `0x0067BEE0` reads capacity at row `+0x1C`; `0x0067BEE5` / `0x0067BEEA` select text at `+0x08`. |
| Haroeris/Seth scheduled opening, `0x0067C800` | `0x0067CE6B` reads capacity at row `+0x1C`; `0x0067CE71` / `0x0067CE76` select text at `+0x08`. |
| Manual temple handler, `0x00419900` | World-name comparisons and opening logs use the same `+0x1C` capacity and `+0x08` text layout; examples include `0x0041A103` / `0x0041A109` / `0x0041A10E` and `0x0041A645` / `0x0041A64A`. |
| Seth portal reply handler, `0x0041A9C0` | Reviewed separately to distinguish portal creation from the name-message repair. |

Original-image evidence logs are `temple-hotfix-original-console.log` and `temple-hotfix-manual-original-console.log`.

## Validation and deployment

A clean Windows x86 MSVC 2005 SP1 build of source commit `4865b0d0e75badaa7d56f8322bd418dbd8746784` succeeded. The resulting GameServer SHA-256 is `B27838E45AF8E0703515B86E4264FF04ABC7E94B45A1E5861EB7078517C051F3`. The build helper checked the PE format and embedded manifest, and static import inspection found Windows system DLL dependencies only. The other seven server EXE hashes were unchanged.

Ghidra inspection of the finalized image confirmed the original string layout in all repaired paths:

| Rebuilt function | Verified instructions |
| --- | --- |
| Shared paired opening, `0x005CCEE0` | Capacity at record `+0x1C` is read at `0x005CD29A` / `0x005CD2AB`; text at `+0x08` is selected at `0x005CD29F` / `0x005CD2A4` and `0x005CD2B0` / `0x005CD2B5`. |
| Haroeris/Seth scheduled opening, `0x005D0210` | `0x005D08F5` reads capacity at `+0x1C`; `0x005D08FB` / `0x005D0900` select text at `+0x08`. |
| Manual temple handler, `0x00414250` | World-name comparisons use the corrected layout, including capacity at `0x00414532`. The single opening log reads capacity at `0x00414A55` and text at `0x00414A5B` / `0x00414A60`; the paired log uses `0x00414A7E` / `0x00414A8F` and the corresponding `+0x08` text accesses. |

The existing ground-teleport repair remains on this hotfix branch; the user confirmed that deployed fork's ground teleport test succeeded before this change. The new image's `CGObjPC::UseTeleport()` at `0x004B4D00` was also checked: it retains the corrected event-type and link-vector accesses, and the obsolete faulty helper is absent. Rebuilt-image evidence is `temple-hotfix-fixed-4865b0d0-console.log` and `temple-hotfix-4865b0d0-functions.json`.

The verified GameServer was deployed to a three-server test farm. Before replacement, each current EXE was backed up and verified against SHA-256 `C0417FC3E61CDEE9E15D62E72F57E9E49454245CEDA5533E466DBF001970D8DA`. Each GameServer was closed gracefully and replaced while stopped.

All three active images match the new build hash and have fresh successful initialization markers, their expected listeners, and established connections to FarmManager and ShardManager. Configuration checksums remained unchanged. After service activation, SMC reported all server modules active, with no inactive connections.

Startup and deployment verification passed. After the subsequent full farm restart, the user confirmed that the displayed temple messages look correct and approved the hotfix. This records acceptance of the observed messages, without claiming an exhaustive test of every schedule, manual-opening variant, or Seth-spawn sequence. No test schedule was added.

## Integration with refreshed master

The repository master was fast-forwarded by 16 commits to match `OpenVSRO/OpenVSRO:master` at `9d323f9bf728d1430be4dbea644b33aa2668734d`. The refreshed master was merged into `hotfix/ground-teleport` in source commit `9fc6281f354474c12137a3f8f8a75afcbe789101`. The eight source files implementing the ground-teleport and temple-name repairs were unchanged by this integration; the PR diff against the refreshed master remains limited to those repairs and their documentation.

A clean Windows x86 MSVC 2005 SP1 build of all eight server modules passed from the synchronized source. The rebuilt GameServer SHA-256 is `AEFD9A007FBB3BBC0229F00F451CA1E078701D017E9BF54F3941A531E4566CD2`. Output hashes, PE format, manifest resources, and static DLL imports were verified. Ghidra inspection of the finalized image reconfirmed the event-type string and teleport-link vector accesses and all three repaired temple-name paths. Static evidence is recorded in `sync-9fc6281f-gameserver-console.log` and `sync-9fc6281f-functions.json`.

The synchronized image has build and static verification. Deployment and gameplay acceptance above refer to the earlier hotfix image; the synchronized image has not yet been deployed for gameplay validation. No pull request was approved or merged as part of this synchronization.
