#include "client/SMasterySlotTable.h"

#include "BSLib/BSDebug.h"                  // BSAssertDialog
#include "client/CGlobalDataManager.h"      // g_GlobalDataManager.GetSkillData
#include "client/Data/CSkillData.h"         // SSkillRecord

namespace
{
    // The skill window rows: no slot for a row of 255; the skills above this mastery level stay out.
    const DWORD SLOT_ROW_NONE      = 255;
    const BYTE  SLOT_MAX_MASTERY_LEVEL = 110;
}

// 0x93E9C0. The slots of the rows were allocated one by one by AddSlot; the list holds copies.
void SMasterySlotTable::Reset()
{
    dwMasteryID = 0;
    nSlotCount = 0;
    listSlots.clear();
    for (size_t i = 0; i < vecRows.size(); ++i)
    {
        SlotRow* pRow = vecRows[i];
        for (size_t j = 0; j < pRow->size(); ++j)
            delete (*pRow)[j];
        delete pRow;
    }
    vecRows.clear();
}

// 0x944710
void SMasterySlotTable::AllocateSlotGroups(int nRows)
{
    for (int i = 0; i < nRows; ++i)
        vecRows.push_back(new SlotRow);
}

// 0x944940. The row is the skill record's dwUISkillColumn.
bool SMasterySlotTable::ContainsSkill(DWORD dwSkillID)
{
    SlotRow* pRow = vecRows[g_GlobalDataManager.GetSkillData(dwSkillID)->dwUISkillColumn];
    for (SlotRow::iterator it = pRow->begin(); it != pRow->end(); ++it)
    {
        if ((*it)->dwSkillID == dwSkillID)
            return true;
    }
    return false;
}
