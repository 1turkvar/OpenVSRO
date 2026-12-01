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

Evidence logs are `temple-hotfix-original-console.log` and `temple-hotfix-manual-original-console.log` under `D:\VSRO\.vsro-billing-ghidra`.

## Validation and deployment

Build, rebuilt-image Ghidra verification, and the three-host rollout will be recorded after completion. The existing ground-teleport repair remains on this hotfix branch; the user confirmed that deployed fork's ground teleport test succeeded before this change. Gameplay confirmation of the new temple messages remains a separate retest.
