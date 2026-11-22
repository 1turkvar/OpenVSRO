#include "SR_GameServer/Quest/QuestScriptData.h"

#include <string.h>

CQuestScriptData* g_pQuestScriptData = NULL;    // 0xC826F4
CQuestScriptData* g_pEventScriptData = NULL;    // 0xC82780

// sub_92CD90. The members are constructed in order (the request, the zeroed position and
// values, the block, the two lists, the "Event" string, the vector); then everything from +0x30
// up to the lists is zero-filled.
CQuestScriptData::CQuestScriptData()
    : m_dw780(0), m_dw784(0), m_w788(0), m_strKind("Event")
{
    m_afPos[2] = 0.0f;
    m_afPos[1] = 0.0f;
    m_afPos[0] = 0.0f;
    memset(m_ab030, 0, 0x778);
    // BUG(GS-2010): the block is zero-filled after its string, vectors and map were constructed:
    // their pointers become NULL (the map's head node and any string buffer leak) and the map
    // is left without a head node.
    memset(&m_Block, 0, 0x2FE0);
}
