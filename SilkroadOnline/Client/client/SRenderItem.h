#pragma once

#include <windows.h>
#include <stddef.h>

class ICompoundObj;

// SRenderItem: one entry of an object renderer queue (CObjRenderer::m_queue, and the {0, model} queues
// SWorld hands to IObjRenderer::RenderItems): a sort key (always 0 in the client) and the model.
struct SRenderItem
{
    DWORD         dwKey;    // +0x00
    ICompoundObj* pModel;   // +0x04
};

C_ASSERT(sizeof(SRenderItem) == 8);
C_ASSERT(offsetof(SRenderItem, pModel) == 4);
