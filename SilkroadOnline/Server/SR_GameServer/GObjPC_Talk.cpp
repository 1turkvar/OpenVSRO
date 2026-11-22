#include "SR_GameServer/GObjPC.h"

#include <string.h>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/LogBuilder.h"
#include "SR_GameServer/GObjPC_Calls.h"

// GObjPC_Talk.cpp: the talk menus of a player (0x4EC8C0 .. 0x4ECBB0, 0x4EF0C0, 0x4F0420 ..
// 0x4F0730). The menu context is the block +0x2018 (slot 86; +0x2024 / +0x2028 are set by the
// menus); the talk menu items of the NPC are the list m_lst2194 (three DWORDs: the name, a
// DWORD, the enabled flag). The menus are only shown while m_fDropRate (+0x2280) is 1.0.

namespace
{

// The most items of a selection list.
const int TALK_MENU_MAX_ITEMS = 64;

// The menus are shown only at 1.0 (fld1 / fcomp: an exact compare).
inline BOOL PC_MenuAllowed(CGObjPC* pPC)
{
    return 1.0f == pPC->m_fDropRate;
}

// The menu context block +0x2018 (six DWORDs; slot 86 returns it).
inline DWORD* PC_MenuContext(CGObjPC* pPC)
{
    return pPC->m_adw2018;
}

} // namespace

// 84 (0x4EC930): 0x30D4 with the kind and the title; kind 4 adds the selection items, kind 5 the
// items, a text and a DWORD. The count is clamped to 0 .. 64 (logged from 64 on); an
// SN_TALK_COMMON_ACCEPT item becomes SN_TALK_COMMON_MAXQUEST once the player has 33 quests.
// The first and the sixth argument go into the menu context. 0 when menus are not allowed.
int CGObjPC::ShowMenu(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4, DWORD dwArg5,
                      DWORD dwArg6, DWORD dwArg7, DWORD dwArg8)
{
    PC_MenuContext(this)[3] = dwArg1;
    PC_MenuContext(this)[4] = dwArg6;
    if (!PC_MenuAllowed(this))
        return 0;

    BYTE byKind = (BYTE)dwArg2;
    CMsg* pMsg = AllocMsgForPeer(0x30D4);
    pMsg->WriteBytes(&byKind, 1);
    *pMsg << (const char*)dwArg3;

    int nCount = (int)dwArg5;
    if (nCount >= TALK_MENU_MAX_ITEMS)
    {
        LogPrintf(0x2000001, "Count is over Max Selection List Item Count! (count:%d, Max:%d)",
                  nCount, TALK_MENU_MAX_ITEMS);
    }
    if (nCount < 0)
        nCount = 0;
    else if (nCount >= TALK_MENU_MAX_ITEMS)
        nCount = TALK_MENU_MAX_ITEMS;

    LPCSTR apszItem[TALK_MENU_MAX_ITEMS];
    memset(apszItem, 0, sizeof(apszItem));
    const LPCSTR* apszIn = (const LPCSTR*)dwArg4;
    for (int i = 0; i < nCount; ++i)
    {
        LPCSTR pszItem = apszIn[i];
        if (CompareStringA(0x400, 0, pszItem, lstrlenA(pszItem), "SN_TALK_COMMON_ACCEPT",
                           lstrlenA("SN_TALK_COMMON_ACCEPT")) == CSTR_EQUAL)
        {
            if (GetRecvQuestCount() >= 0x21)
                apszItem[i] = "SN_TALK_COMMON_MAXQUEST";
            else
                apszItem[i] = apszIn[i];
        }
        else
        {
            apszItem[i] = apszIn[i];
        }
    }

    if (byKind == 4)
    {
        BYTE byCount = (BYTE)nCount;
        pMsg->WriteBytes(&byCount, 1);
        for (int i = 0; i < nCount; ++i)
            *pMsg << apszItem[i];
    }
    else if (byKind == 5)
    {
        BYTE byCount = (BYTE)nCount;
        pMsg->WriteBytes(&byCount, 1);
        for (int i = 0; i < nCount; ++i)
            *pMsg << apszItem[i];
        *pMsg << (const char*)dwArg7;
        pMsg->WriteBytes(&dwArg8, 4);
    }
    SendMsgToPeer(pMsg);
    return 1;
}

// 85 (0x4ECB60): sub_5107C0.
void CGObjPC::TerminateMenu()
{
    GObjPC_TerminateMenu(this);
}

// 86 (0x4ECBB0): the menu context block.
int CGObjPC::GetMenuContext()
{
    return (int)PC_MenuContext(this);
}

// 206 (0x4EC8C0): 0x3514 (DWORD, BYTE, text); the first and the fourth argument go into the
// menu context.
int CGObjPC::ShowRewardWindow(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4)
{
    PC_MenuContext(this)[3] = dwArg1;
    PC_MenuContext(this)[4] = dwArg4;
    CMsg* pMsg = AllocMsgForPeer(0x3514);
    pMsg->WriteBytes(&dwArg1, 4);
    pMsg->WriteBytes(&dwArg2, 1);
    *pMsg << (const char*)dwArg3;
    SendMsgToPeer(pMsg);
    return 1;
}

// 227 (0x4EF0C0): the interactions of the object (sub_484EE0: the count, then the kinds), the
// job state and, unless it is 4, the trijob level.
void CGObjPC::WriteAvailableInteractions(DWORD /*dwArg1*/, CMsg* pMsg)
{
    BYTE byJobState = GetJobState();
    BYTE byCount = (BYTE)m_setInteraction.size();
    pMsg->WriteBytes(&byCount, 1);
    for (std::set<BYTE>::const_iterator it = m_setInteraction.begin();
         it != m_setInteraction.end(); ++it)
    {
        pMsg->WriteBytes(&*it, 1);
    }
    pMsg->WriteBytes(&byJobState, 1);
    if (byJobState != 4)
    {
        BYTE byLevel = TrijobBlock_GetLevel(&m_Trijob);
        pMsg->WriteBytes(&byLevel, 1);
    }
}

// sub_4F0540 (player in eax; CGObjPC::vf214, sub_4F0420, sub_5107C0): the talk menu items go.
void GObjPC_ClearTalkMenu(CGObjPC* pPC)
{
    pPC->m_lst2194.clear();
}

// sub_4F0420 (count in eax, player in ecx, the items pushed; CGObjChar::vf227): the talk menu
// items of an NPC become the player's (each one enabled: its third DWORD is set to 1 in the
// caller's array too). Only while menus are allowed.
void GObjPC_ShowTalkMenu(DWORD dwCount, CGObjChar* pChar, GOBJ_TALK_MENU_ITEM* pItems)
{
    CGObjPC* pPC = static_cast<CGObjPC*>(pChar);
    GObjPC_ClearTalkMenu(pPC);
    if (!PC_MenuAllowed(pPC) || (int)dwCount <= 0)
        return;
    for (int n = (int)dwCount; n; --n, ++pItems)
    {
        pItems->adw[2] = 1;
        PC_LIST2194_ENTRY entry;
        entry.adw[0] = pItems->adw[0];
        entry.adw[1] = pItems->adw[1];
        entry.adw[2] = pItems->adw[2];
        pPC->m_lst2194.push_back(entry);
    }
}

// 162 (0x4F0730): menus are allowed and the player has talk menu items.
int CGObjPC::IsFirstTalkMenuEnable()
{
    return PC_MenuAllowed(this) && m_lst2194.size() != 0;
}

// 163 (0x4F05D0): the enabled talk menu items as a selection menu (kind 4) titled by the NPC
// (+0x1D20) that is the first target and allows it (slot 162); the menu ends (sub_5107C0)
// without an NPC target. An empty selection throws (out of range).
void CGObjPC::ShowFirstTalkMenu()
{
    CGObjChar* pNPC = (CGObjChar*)GObjChar_GetFirstTarget(this);
    if (!pNPC || !pNPC->IsNPCNPC())
    {
        GObjPC_TerminateMenu(this);
        return;
    }
    if (!pNPC->IsFirstTalkMenuEnable())
        return;
    std::vector<DWORD> vecItem;
    for (std::list<PC_LIST2194_ENTRY>::iterator it = m_lst2194.begin(); it != m_lst2194.end();
         ++it)
    {
        if (it->adw[2])
            vecItem.push_back(it->adw[0]);
    }
    DWORD* pItems = &vecItem[0];
    ShowMenu(0, 4, *(DWORD*)((BYTE*)pNPC + 0x1D20), (DWORD)pItems, (DWORD)vecItem.size(), 0, 0,
             0);
}

// 164 (0x4F0490): without the second argument (always while menus are not allowed) the first
// item of the name (case-insensitive) is removed; with it nothing changes. The original returns
// a pointer in both cases (nonzero).
BOOL CGObjPC::EnableTalkMenuItem(DWORD dwArg1, DWORD dwArg2)
{
    if (!PC_MenuAllowed(this))
        dwArg2 = 0;
    LPCSTR pszName = (LPCSTR)dwArg1;
    for (std::list<PC_LIST2194_ENTRY>::iterator it = m_lst2194.begin(); it != m_lst2194.end();
         ++it)
    {
        LPCSTR pszItem = (LPCSTR)it->adw[0];
        if (CompareStringA(0x400, NORM_IGNORECASE | SORT_STRINGSORT, pszItem, lstrlenA(pszItem),
                           pszName, lstrlenA(pszName)) == CSTR_EQUAL && !dwArg2)
        {
            m_lst2194.erase(it);
            return TRUE;
        }
    }
    return TRUE;
}
