#include "CIFConfirmbox.h"
#include "SGWndRuntimeClass.h"
#include "SClientNetView.h"
#include "SDisplayConfig.h"
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "StringConvert.h"                      // WideToLString
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <imm.h>                                // HIMC (CIFEdit_SetEditStyle)
#include <string>
#include <new>                                  // placement new

// --- runtime-class records ---
// 0x00EE940C (registered at 0xD6A460): "CIFConfirmbox", sizeof 0x384, base CIFStatic.
SGWndRuntimeClass g_CIFConfirmboxRuntimeClass("CIFConfirmbox", CIFConfirmbox::CreateObject,
                                              CIFConfirmbox::DestroyObject, &g_CIFStaticRuntimeClass,
                                              sizeof(CIFConfirmbox), 0);

// 0xD9A3F4: the CIFConfirmbox message map {base map 0xD9E6CC (CIFWnd's), entries 0xEB59C0}: WM_CHAR
// (0x102) -> OnChar 0x62CE80; command 1 of child 7 (the OK button) -> SubmitInput 0x62CBE0. The
// handlers are stored by a dynamic initializer (0xD6A480); the dispatcher is the unported 0xB92790.
extern BYTE g_CIFConfirmboxMessageMap_D9A3F4;

// --- unported controls of the layout ---
// 0x62C6A0: CIFBltImage::LoadCompressedBitmap (the image control, child 4).
extern char (__thiscall* CIFBltImage_LoadCompressedBitmap)(CIFWnd* pImage, int nWidth, int nHeight,
                                                            int nPackedSize, size_t nDataSize,
                                                            const BYTE* pData);                    // 0x62C6A0
// 0x635070: CIFEdit::SetEditStyle (the edit control, child 6).
extern HIMC (__thiscall* CIFEdit_SetEditStyle)(CIFWnd* pEdit, int nStyle);                         // 0x635070
// 0x8B4400: the font's mask of colour slot nSlot (5: every slot).
extern void (__thiscall* CGFontTexture_SetMaskSlot)(void* font, int nSlot, DWORD dwMask);          // 0x8B4400

namespace
{
    const char* const s_szConfirmboxLayout = "resinfo\\ifconfirmbox.txt";

    const DWORD OVERLAY_COLOR = 0xCC000000;   // the screen behind the box darkened
    const int   BOX_HALF_WIDTH  = 199;        // the box (child 2) is centred on the screen
    const int   BOX_HALF_HEIGHT = 117;
    const int   FONT_MASK_ALL_SLOTS = 5;
    const int   EDIT_STYLE = 2;
}

// 0x62CA50
CIFConfirmbox::CIFConfirmbox()   // : CIFStatic() (0x64D5F0)
{
    m_bSubmitted = 0;
}

// 0x62CA90 (scalar deleting 0x62CBC0, CTextBoard thunk 0x62CB30)
CIFConfirmbox::~CIFConfirmbox()
{
    // ~CIFStatic (0x64D690) - implicit.
}

// 0x62CB50
CIFConfirmbox* CIFConfirmbox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFConfirmbox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFConfirmbox();
}

// 0x62CA20
void CIFConfirmbox::DestroyObject(CIFConfirmbox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFConfirmbox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x62CA80)
void* CIFConfirmbox::GetClassMetadataAddress()
{
    return &g_CIFConfirmboxRuntimeClass;
}

// slot 1 (0x62CB40): the dword at record+0x0C (0xEE9418).
int CIFConfirmbox::GetClassMetadataValue()
{
    return (int)g_CIFConfirmboxRuntimeClass.pParent;
}

// slot 3 (0x62CA40)
void* CIFConfirmbox::GetSharedDispatchMetadata()
{
    return &g_CIFConfirmboxMessageMap_D9A3F4;
}

// slot 10 (0x62CD10)
char CIFConfirmbox::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szConfirmboxLayout);
    SetOverlayColor(OVERLAY_COLOR);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    SetExtentAlias(GetCurrentDisplayConfig()->nScreenWidth, GetCurrentDisplayConfig()->nScreenHeight);

    SIZE sizeBox;
    m_resource.FindValueByKey(CONTROL_BOX, true)->GetSize(&sizeBox);   // read but unused
    CIFWnd* pBox = m_resource.FindValueByKey(CONTROL_BOX, true);
    pBox->MoveTo(GetCurrentDisplayConfig()->nScreenWidth / 2 - BOX_HALF_WIDTH,
                 GetCurrentDisplayConfig()->nScreenHeight / 2 - BOX_HALF_HEIGHT);
    m_resource.CreateControlsFromLayout(LString("MainBox"), m_resource.FindValueByKey(CONTROL_BOX, true));

    CGFontTexture_SetMaskSlot(m_resource.FindValueByKey(CONTROL_LABEL3, true)->m_fontTexture, FONT_MASK_ALL_SLOTS, 3);
    CGFontTexture_SetMaskSlot(m_resource.FindValueByKey(CONTROL_LABEL5, true)->m_fontTexture, FONT_MASK_ALL_SLOTS, 1);
    CGFontTexture_SetMaskSlot(m_resource.FindValueByKey(CONTROL_OK, true)->m_fontTexture, FONT_MASK_ALL_SLOTS, 1);
    CIFEdit_SetEditStyle(m_resource.FindValueByKey(CONTROL_EDIT, true), EDIT_STYLE);
    return 1;
}

// 0x62CE80
int CIFConfirmbox::OnChar(int nChar, int /*nRepeat*/, int /*nFlags*/)
{
    if ( m_bSubmitted )
        return 1;
    if ( nChar != VK_RETURN )
        return 0;
    SubmitInput();
    m_bSubmitted = 1;
    return 1;
}

// 0x62CBE0
void CIFConfirmbox::SubmitInput()
{
    CTextBoard* pEditText = m_resource.FindValueByKey(CONTROL_EDIT, true);
    LString strNarrow = WideToLString(pEditText->m_textString.c_str());
    std::string strText(strNarrow.c_str());
    g_pClientNet->vfptr->SendConfirmationText(g_pClientNet, &strText);
    CGWnd::SetEnabled(0);
}

// 0x62CAB0
char CIFConfirmbox::LoadConfirmationBitmap(int nWidth, int nHeight, int nPackedSize, size_t nDataSize,
                                           const BYTE* pData)
{
    return CIFBltImage_LoadCompressedBitmap(m_resource.FindValueByKey(CONTROL_IMAGE, true),
                                            nWidth, nHeight, nPackedSize, nDataSize, pData);
}

// 0x62CAF0
void CIFConfirmbox::ResetInput()
{
    CIFWnd* pEdit = m_resource.FindValueByKey(CONTROL_EDIT, true);
    pEdit->SetText(L"");
    pEdit->SetFocusWindow();
    m_bSubmitted = 0;
}
