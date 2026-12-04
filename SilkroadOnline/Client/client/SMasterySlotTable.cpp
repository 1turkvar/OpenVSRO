#include "client/SMasterySlotTable.h"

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
