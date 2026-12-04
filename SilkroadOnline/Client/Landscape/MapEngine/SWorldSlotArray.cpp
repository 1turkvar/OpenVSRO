#include "Landscape/MapEngine/SWorldSlotArray.h"
#include <stdlib.h>   // free
#include <string.h>   // memset
#include <new>        // operator new

// 0x9EFB60
void SWorldSlotArray::Reset(int nNewCount, int nNewParam)
{
    nParam = nNewParam;
    DWORD* pdwOld = pdwSlots;
    nCount = nNewCount;
    if ( pdwOld )
        free(pdwOld);   // operator new (malloc) below
    pdwSlots = static_cast<DWORD*>(operator new(sizeof(DWORD) * nCount));
    memset(pdwSlots, 0, sizeof(DWORD) * nCount);
}
