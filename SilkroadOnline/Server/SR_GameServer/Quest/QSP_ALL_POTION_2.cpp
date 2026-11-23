#include "SR_GameServer/Quest/QSP_ALL_POTION_2.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObj.h"

// QSP_ALL_POTION_2.cpp: the quest object of QSP_ALL_POTION_2 (0x88CBF0 .. 0x88E670); only the
// helper sub_88CBF0 so far.

// sub_88CBF0. BUG(GS-2456): the binary passes the address of its return address as the result
// of DelItem_EXT; the checked WORD (the argument slot, zeroed) never changes. The rewrite gives
// DelItem_EXT a scratch DWORD and checks the untouched one (the return address overwrite is
// not reproduced).
BOOL QSP_DeleteItemCount(int nCount, IGObj* pObj, const char* pszCodeName)
{
    DWORD dwChecked = 0;
    DWORD dwScratch = 0;
    while (nCount > 0)
    {
        int nStack = pObj->InquireSameItem(0, (DWORD)(DWORD_PTR)pszCodeName, 1, (DWORD)-1, 1);
        if (!nStack)
            return FALSE;
        int nSlot = pObj->InquireSameItem(0, (DWORD)(DWORD_PTR)pszCodeName, 0, (DWORD)-1, 1);
        if (nCount < nStack)
        {
            pObj->DelItem_EXT(0, (DWORD)nSlot, (DWORD)nCount, (DWORD)(DWORD_PTR)&dwScratch, 0, 0);
            if ((WORD)dwChecked == 1)
                return TRUE;
            BSAssertFail();
            return FALSE;
        }
        pObj->DelItem_EXT(0, (DWORD)nSlot, (DWORD)nStack, (DWORD)(DWORD_PTR)&dwScratch, 0, 0);
        if ((WORD)dwChecked != 1)
        {
            BSAssertFail();
            return FALSE;
        }
        nCount -= nStack;
    }
    return TRUE;
}
