#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ReferenceData.h"

// RefInstanceGenerator.cpp: the game server's part of ServerCommon\RefInstanceGenerator.cpp of
// the original (0x6B7140 .. 0x71B880 of SR_GameServer). The builders and loaders shared with
// the shard manager are in ReferenceData.cpp and the RefData*.cpp files; the members here are
// the lookups only the game server has.

// sub_6BF270. The grade is compared as an int: a grade of 0xFF never matches.
bool RefObjItem::IsGradeItemOf(const ITEM_GRADE_INFO* pInfo) const
{
    return CheckGradeKind(pInfo) == 1
        && pInfo->byKind == Rarity
        && (int)pInfo->byGrade + 1 == (int)ItemClass
        && pInfo->byExtra == (BYTE)Params[7].Param;
}

// sub_6BF4D0 (std::find_if sub_6E26C0 with a copy of the info; the checked iterator's throws
// cannot happen inside the range).
RefObjItem* CReferenceData::FindGradeItem(const ITEM_GRADE_INFO* pInfo)
{
    ITEM_GRADE_INFO info = *pInfo;
    for (RefSpecialItemVector::iterator it = m_vecSpecialItem.begin();
         it != m_vecSpecialItem.end(); ++it)
    {
        RefObjItem* pItem = static_cast<RefObjItem*>(*it);
        if (pItem->IsGradeItemOf(&info))
            return pItem;
    }
    return NULL;
}
