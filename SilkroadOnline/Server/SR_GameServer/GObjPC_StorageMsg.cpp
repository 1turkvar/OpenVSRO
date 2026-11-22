#include "SR_GameServer/GObjPC_StorageMsg.h"

#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/RefDataShop.h"
#include "SR_GameServer/StorageUpdate.h"

namespace
{

// The gold limits of an operation: 0x0A and 0x18 / the others (as in Msg_ReadStorageUpdate).
const __int64 STORAGE_MSG_GOLD_LIMIT_SMALL = 100000000;
const __int64 STORAGE_MSG_GOLD_LIMIT = 1000000000;

// The answer form of the operations that have one.
const int STORAGE_MSG_MODE_ANSWER = 1;

// The moved stacks of an operation (0x00, 0x23 / 0x24 answers): their count, then per stack
// the operation of the update and the slots and the count of the stack.
void WriteSubStacks(CMsg* pMsg, const STORAGE_UPDATE* pUpdate)
{
    BYTE byCount = (BYTE)pUpdate->m_vecSub.size();
    *pMsg << byCount;
    for (size_t i = 0; i < pUpdate->m_vecSub.size(); ++i)
    {
        const STORAGE_UPDATE& sub = pUpdate->m_vecSub.at(i);
        *pMsg << pUpdate->m_byOperation;
        *pMsg << sub.m_bySrcSlot;
        *pMsg << sub.m_bySlot;
        *pMsg << sub.m_wCount;
    }
}

} // namespace

void Msg_WriteStorageUpdate(CMsg* pMsg, STORAGE_UPDATE* pUpdate, int nMode)
{
    *pMsg << pUpdate->m_byOperation;

    // RefPrice_SetCost of currency 0 inlined: the clamped gold amount (+0x90) is set again; a
    // second silk price is asserted and nothing is set.
    __int64 nLimit = (pUpdate->m_byOperation == 0x0A || pUpdate->m_byOperation == 0x18)
                   ? STORAGE_MSG_GOLD_LIMIT_SMALL : STORAGE_MSG_GOLD_LIMIT;
    __int64 nGold = pUpdate->m_List.anValue[0];
    if (nGold < 0)
        nGold = 0;
    else if (nGold >= nLimit)
        nGold = nLimit;
    if (RefPrice_GetCurrencyTypeTable()[0] == 3 &&
        RefPrice_GetSilkCost(*(const RefPrice*)&pUpdate->m_List))
    {
        BSAssertFail();
    }
    else
    {
        pUpdate->m_List.nCount |= 1;
        pUpdate->m_List.anValue[0] = nGold;
    }

    BYTE byOperation = pUpdate->m_byOperation;
    switch (byOperation)
    {
    case 0x00:
    case 0x10:
        if (byOperation == 0x10)
            *pMsg << pUpdate->m_dw30;
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_bySlot;
        *pMsg << pUpdate->m_wCount;
        if (nMode == STORAGE_MSG_MODE_ANSWER && pUpdate->m_byOperation == 0x00)
            WriteSubStacks(pMsg, pUpdate);
        break;

    case 0x01:
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_bySlot;
        *pMsg << pUpdate->m_wCount;
        if (nMode != STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_dw0C;
        break;

    case 0x02:
    case 0x03:
    case 0x1E:
    case 0x1F:
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_bySlot;
        if (nMode != STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_dw0C;
        break;

    case 0x04:
        *pMsg << pUpdate->m_bySrcSlot;
        if (nMode == STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_bySlot;
        break;

    case 0x05:
        *pMsg << pUpdate->m_bySrcSlot;
        break;

    case 0x06:
    case 0x11:
    case 0x1C:
        if (byOperation == 0x11)
            *pMsg << pUpdate->m_dw30;
        else if (byOperation == 0x1C)
            *pMsg << pUpdate->m_dwOwnerID;
        if (nMode == STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_bySlot;
        else
            *pMsg << pUpdate->m_dw0C;
        break;

    case 0x07:
    case 0x12:
    case 0x17:
        if (byOperation == 0x12)
            *pMsg << pUpdate->m_dw30;
        if (pUpdate->m_byOperation == 0x17)
            *pMsg << pUpdate->m_dw118;
        *pMsg << pUpdate->m_bySrcSlot;
        break;

    case 0x08:
    case 0x13:
    case 0x2B:
        if (byOperation == 0x13)
            *pMsg << pUpdate->m_dw30;
        if (nMode == STORAGE_MSG_MODE_ANSWER)
        {
            // The slots of the bought stacks, then (0x2B) the moved stacks.
            BYTE bySlots = (BYTE)pUpdate->m_vec64.size();
            *pMsg << pUpdate->m_by02;
            *pMsg << pUpdate->m_bySrcSlot;
            *pMsg << bySlots;
            for (int i = 0; i < bySlots; ++i)
                *pMsg << pUpdate->m_vec64.at(i);
            *pMsg << pUpdate->m_wCount;
            if (pUpdate->m_byOperation == 0x2B)
            {
                BYTE byCount = (BYTE)pUpdate->m_vecSub.size();
                *pMsg << byCount;
                for (int i = 0; i < byCount; ++i)
                {
                    *pMsg << pUpdate->m_vecSub.at(i).m_bySrcSlot;
                    *pMsg << pUpdate->m_vecSub.at(i).m_wCount;
                }
            }
        }
        else
        {
            *pMsg << pUpdate->m_by02;
            *pMsg << pUpdate->m_bySrcSlot;
            *pMsg << pUpdate->m_wCount;
            *pMsg << pUpdate->m_dw0C;
        }
        break;

    case 0x09:
    case 0x14:
        if (byOperation == 0x14)
            *pMsg << pUpdate->m_dw30;
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_wCount;
        *pMsg << pUpdate->m_dw0C;
        if (nMode == STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_byIndex;
        break;

    case 0x0A:
        if (pUpdate->m_List.anValue[0] >= 0xFFFFFFFFi64)
            BSAssertFail();
        *pMsg << pUpdate->m_List.anValue[0];
        break;

    case 0x0B:
    case 0x0C:
    case 0x0D:
    case 0x20:
    case 0x21:
        if (pUpdate->m_List.anValue[0] == 0x7FFFFFFFFFFFFFFFi64)
            BSAssertFail();
        *pMsg << pUpdate->m_List.anValue[0];
        break;

    case 0x0E:
    case 0x15:
        *pMsg << pUpdate->m_bySlot;
        if (nMode == STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_by08;
        break;

    case 0x0F:
    case 0x16:
        *pMsg << pUpdate->m_bySrcSlot;
        if (nMode == STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_by08;
        break;

    case 0x18:
        if (nMode != STORAGE_MSG_MODE_ANSWER)
        {
            if (pUpdate->m_List.anValue[4] >= 0xFFFFFFFFi64)
                BSAssertFail();
            *pMsg << pUpdate->m_w12;
            *pMsg << pUpdate->m_by14;
            *pMsg << pUpdate->m_by02;
            *pMsg << pUpdate->m_bySrcSlot;
            *pMsg << pUpdate->m_str11C;
            *pMsg << pUpdate->m_wCount;
            *pMsg << pUpdate->m_List.anValue[4];
            *pMsg << pUpdate->m_dw0C;
        }
        else
        {
            BYTE bySlots = (BYTE)pUpdate->m_vec64.size();
            *pMsg << pUpdate->m_w12;
            *pMsg << pUpdate->m_by14;
            *pMsg << pUpdate->m_by02;
            *pMsg << pUpdate->m_bySrcSlot;
            *pMsg << bySlots;
            for (std::vector<BYTE>::const_iterator it = pUpdate->m_vec64.begin();
                 it != pUpdate->m_vec64.end(); ++it)
            {
                BYTE bySlot = *it;
                *pMsg << bySlot;
            }
            *pMsg << pUpdate->m_wCount;
        }
        break;

    case 0x1A:
    case 0x1B:
        *pMsg << pUpdate->m_dw0C;
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_bySlot;
        break;

    case 0x1D:
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_bySlot;
        *pMsg << pUpdate->m_wCount;
        if (nMode != STORAGE_MSG_MODE_ANSWER)
            *pMsg << pUpdate->m_dw0C;
        break;

    case 0x22:
        if (nMode == STORAGE_MSG_MODE_ANSWER)
        {
            *pMsg << pUpdate->m_bySlot;
            *pMsg << pUpdate->m_byIndex;
            *pMsg << pUpdate->m_wCount;
        }
        break;

    case 0x23:
    case 0x24:
        *pMsg << pUpdate->m_bySrcSlot;
        if (nMode == STORAGE_MSG_MODE_ANSWER)
        {
            *pMsg << pUpdate->m_bySlot;
            *pMsg << pUpdate->m_wCount;
            WriteSubStacks(pMsg, pUpdate);
        }
        else
        {
            *pMsg << pUpdate->m_bySlot;
        }
        break;

    case 0x27:
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_bySlot;
        *pMsg << pUpdate->m_wCount;
        break;

    case 0x28:
        *pMsg << pUpdate->m_adwParam[3];
        *pMsg << pUpdate->m_bySrcSlot;
        *pMsg << pUpdate->m_bySlot;
        *pMsg << pUpdate->m_wCount;
        break;

    case 0x29:
        if (nMode == STORAGE_MSG_MODE_ANSWER)
        {
            BYTE byValue = (BYTE)pUpdate->m_adwParam[2];
            *pMsg << byValue;
            *pMsg << pUpdate->m_adwParam[3];
            *pMsg << pUpdate->m_wCount;
        }
        break;

    case 0x2A:
        *pMsg << pUpdate->m_bySlot;
        break;

    default:
        BSAssertFail();
        break;
    }
}
