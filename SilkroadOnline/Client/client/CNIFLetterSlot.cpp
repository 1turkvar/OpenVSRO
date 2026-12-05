#include "CNIFLetterSlot.h"
#include "CNIFStatic.h"
#include "SLetter.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8850: "CNIFLetterSlot", sizeof 0x4F4, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFLetterSlotRuntimeClass("CNIFLetterSlot", CNIFLetterSlot::CreateObject,
                                               CNIFLetterSlot::DestroyObject, &g_CNIFBarWndRuntimeClass,
                                               sizeof(CNIFLetterSlot), 0);

// 0xD939D8: the CNIFLetterSlot message map, walked by the unported dispatcher.
extern BYTE g_CNIFLetterSlotMessageMap_D939D8;

// --- foreign (unported): CNIFLetter, the row's parent ---
// Take pSlot as one of the list's rows.
extern void (__thiscall* CNIFLetter_RegisterSlot)(CGWnd* pLetterWnd, CNIFLetterSlot* pSlot);     // 0x5C3FC0
// Select the letter of the row pSlot.
extern void (__thiscall* CNIFLetter_SelectLetterSlot)(CGWnd* pLetterWnd, CNIFLetterSlot* pSlot); // 0x5C29C0
// Open the selected letter.
extern void (__thiscall* CNIFLetter_OpenSelectedLetter)(CGWnd* pLetterWnd);                      // 0x5C0D60

// 0x5BED50
CNIFLetterSlot::CNIFLetterSlot()   // : CNIFBarWnd() (0x472480)
    : m_pLetter(NULL),
      m_byRowNumber(0xFF)
{
}

// 0x5BED90: nothing of its own; then ~CNIFBarWnd (0x472540).
CNIFLetterSlot::~CNIFLetterSlot()
{
}

// 0x5BF660
CNIFLetterSlot* CNIFLetterSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFLetterSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFLetterSlot();
}

// 0x5BEB50
void CNIFLetterSlot::DestroyObject(CNIFLetterSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFLetterSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5BED80)
void* CNIFLetterSlot::GetClassMetadataAddress()
{
    return &g_CNIFLetterSlotRuntimeClass;
}

// slot 1 (0x5BF650): the dword at record+0x0C (0xEE885C).
int CNIFLetterSlot::GetClassMetadataValue()
{
    return (int)g_CNIFLetterSlotRuntimeClass.pParent;
}

// slot 3 (0x5BED40)
void* CNIFLetterSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFLetterSlotMessageMap_D939D8;
}

// slot 17 (0x5C2B10)
char CNIFLetterSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN )
    {
        if ( m_pLetter )
            CNIFLetter_SelectLetterSlot(GetParent(), this);
    }
    else if ( pMsg->message == WM_LBUTTONDBLCLK )
    {
        if ( m_pLetter )
        {
            CNIFLetter_SelectLetterSlot(GetParent(), this);
            CNIFLetter_OpenSelectedLetter(GetParent());
        }
    }
    return 1;
}

// 0x5C4110
int CNIFLetterSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pTitle = static_cast<CNIFWnd*>(FindChildById(CONTROL_TITLE));
    m_pDate  = static_cast<CNIFStatic*>(FindChildById(CONTROL_DATE));
    CNIFLetter_RegisterSlot(GetParent(), this);
    return 0;
}

// 0x5BEDB0
void CNIFLetterSlot::SetReadState(BYTE byReadState)
{
    if ( byReadState == READ_STATE_UNREAD )
    {
        m_pTitle->m_font.AddMaskSlot(CNGFontTexture::SLOT_NORMAL, CNGFontTexture::STYLE_BOLD);
        m_pDate->m_font.AddMaskSlot(CNGFontTexture::SLOT_NORMAL, CNGFontTexture::STYLE_BOLD);
    }
    else if ( byReadState == READ_STATE_READ )
    {
        m_pTitle->m_font.ClearMaskSlot(CNGFontTexture::SLOT_NORMAL, CNGFontTexture::STYLE_BOLD);
        m_pDate->m_font.ClearMaskSlot(CNGFontTexture::SLOT_NORMAL, CNGFontTexture::STYLE_BOLD);
    }
    m_pTitle->m_font.SelectState(0);
    m_pDate->m_font.SelectState(0);
    m_pTitle->SetText(m_pTitle->GetText());
    m_pDate->SetText(m_pDate->GetText());
}

// 0x5C13D0
void CNIFLetterSlot::SetLetter(SLetter* pLetter)
{
    m_pLetter = pLetter;
    if ( !pLetter )
    {
        m_pTitle->SetVisible(0);
        m_pDate->SetVisible(0);
        return;
    }

    m_pTitle->SetText(pLetter->strTitle.c_str());
    const DWORD dwTime = pLetter->dwPackedTime;
    int nHour = (int)((dwTime >> 15) & 0x1F);
    LWString strHalfDay;
    if ( nHour <= 12 )
    {
        strHalfDay = *g_TextStringManager.GetText(L"UIIT_STT_LETTER_FORENOON");
    }
    else
    {
        nHour -= 12;
        strHalfDay = *g_TextStringManager.GetText(L"UIIT_STT_LETTER_AFTEMOON");
    }
    // BUG(CL-2020): the original passes the address of the string's buffer union for %s, which is
    // the text only while it is shorter than 8 characters (else the heap pointer is printed as text).
    m_pDate->SetTextFormatted(L"%0.2d-%0.2d-%0.2d %s %0.2d:%0.2d",
                              (int)(dwTime & 0x3F), (int)((dwTime >> 6) & 0x0F), (int)((dwTime >> 10) & 0x1F),
                              strHalfDay.c_str(), nHour, (int)((dwTime >> 20) & 0x3F));
    m_pTitle->SetVisible(1);
    m_pDate->SetVisible(1);
    SetReadState(pLetter->byReadState);
}
