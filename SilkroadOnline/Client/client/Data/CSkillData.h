#pragma once

// CSkillData.h: a static game-data row of the skill table (skilldataenc.txt / skilldata_*.txt),
// sibling of CItemData / CCharacterData. RTTI .?AVCSkillData@@, ctor 0x9609E0, dtor body 0x960240,
// scalar deleting dtor 0x960980 (vtable slot 0), ParseRecord 0x9602B0. Created by
// CGlobalDataManager::CreateAndRegisterSkillRecord 0x936E40 and filed in its skill map (+0x16C).
//
// NOT PORTED YET: only the virtual destructor is declared here, because CGlobalDataManager deletes
// the records through it (ClearReferenceObjects 0x925860, ReleaseAllData 0x94DC00). Layout notes
// (coverage/sro_client_class_notes/SN3_sonnet_classes.md): +0x4 effect block (0x3B8), +0x3BC
// accumulated block (0x3B8), +0x774 strings, +0x9DC enabled BYTE, +0x9E0 int[24], +0xA40 BYTE[24],
// +0xAB8 / +0xAC4 LList<BYTE> previous / next levels.

#include <windows.h>

class CSkillData
{
public:
    virtual ~CSkillData();                                                     // 0 (0x960980)
};
