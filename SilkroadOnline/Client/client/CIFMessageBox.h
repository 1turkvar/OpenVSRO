#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LString / LWString / LHashMap
#include "BSNet/CClassLink.h"     // CClassLink<T>
#include "CIFFrame.h"
#include "SUIEventInfo.h"

class CIFStatic;
class CIFButton;
class CIFListCtrl;

// CIFMessageBox (RTTI .?AVCIFMessageBox@@, source IFMessageBox.cpp): the general message / question
// box of the game. A framed window (resinfo\ifmessagebox.txt section "Create", frame
// interface\messagebox\msgbox2_window_) with a title and a drag area. Two independent switches shape
// it: SwitchBoxType loads one control layout ("MsgBoxINIF", "MsgBoxStore", ... sections of the
// layout file), SetupMessageBox fills it for one message type (the texts, sizes and button
// positions). The buttons notify a target window (m_pNotifyTarget, else the parent) with commands
// 0x8074 .. 0x8077. sizeof 0xCA0: the factory CreateObject (0x644960) allocates 3232 bytes.
// Runtime-class record 0xEE95A0 (registered at 0xD6ABF0 under CIFFrame's 0xEECB14).
//
// Primary vtable 0xD9B9CC (50 slots = CIFFrame's); overrides:
//   0 0x640EE0 GetClassMetadataAddress   1 0x640F00 GetClassMetadataValue   2 0x641380 ~CIFMessageBox
//   3 0x63B410 GetSharedDispatchMetadata 5 0x63BF40 OnTimer                 10 0x63E380 OnCreate
//  12 0x63D340 UpdateChildrenAndOrder   21 0x63B5E0 SetExtentAlias         23 0x63B630 SetVisible
//  45 0x63B600 SetText
// Secondary (CTextBoard, 0xD9B984): only slot 0 0x640EF0 (dtor thunk).
class CIFMessageBox : public CIFFrame
{
public:
    // --- CIFFrame slot overrides ---
    // slot 0 (0x640EE0): the CIFMessageBox runtime-class record (0xEE95A0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x640F00): the record's +0x0C dword (its base-class link).
    virtual int GetClassMetadataValue();
    // slot 2: real destructor 0x640D60 (scalar deleting 0x641380 frees through MemCacheFree).
    virtual ~CIFMessageBox();
    // slot 3 (0x63B410): the CIFMessageBox message map (0xD9B174).
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x63BF40): timer 10 (the auto-close / answer timeout): kill it, then answer a party
    // join request (type 14) with "yes" or close the box.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x63E380): build the box: the "Create" layout, the frame, the title (child 1000) and
    // the drag area (child 1001). AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x63D340): per-frame update of the input layouts: read the numbers typed in the
    // edits (clamped to their limits) and show the resulting total. Replaces the CIFWnd fade update.
    virtual void UpdateChildrenAndOrder();
    // slot 21 (0x63B5E0): CIFTileWnd's resize, then LayoutChildren.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 23 (0x63B630): show: quantity 1, the open sound, bring to front; hide: the close sound.
    virtual int SetVisible(unsigned char bVisible);
    // slot 45 (0x63B600): the title text.
    virtual char SetText(const wchar_t* pszText);

public:
    // 0x6442B0
    CIFMessageBox();

    // 0x644960: factory create entry of the runtime-class record: MemCacheAlloc(0xCA0) + ctor; NULL
    // when the allocation fails.
    static CIFMessageBox* CreateObject();
    // 0x63B3B0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFMessageBox* pObject);

    // --- layout / message type ---
    // 0x643C20: remove the controls of the current layout, reset the dialog state and load layout
    // byLayout (LAYOUT_*; 0 = none).
    void  SwitchBoxType(BYTE byLayout);
    // 0x644C90: fill the box for message type nType (MSGBOX_*). dwParam is kept as the "default"
    // parameter; its meaning depends on the type (flags, a record pointer, the plain function a
    // MSGBOX_NO_ACCOUNT box calls, ...).
    void  SetupMessageBox(int nType, DWORD dwParam);
    // 0x63B4D0: forget the current layout's controls and values.
    void  ResetDialogState();
    // 0x63B420: place the title and the drag area, size the layout's main child (child 0).
    void  LayoutChildren();
    // 0x63BA10: stretch the three labels over the box and centre the visible buttons in a row.
    void  LayoutButtons();
    // 0x63E650: show (load "ConfirmPoint", child 400) or remove the confirm-point controls.
    void  ShowConfirmPoint(char bShow);

    // --- named parameters ---
    // 0x644410: params[strName] = dwValue.
    void  SetParam(const char* pszName, DWORD dwValue);
    // 0x641DB0: params[strName], -1 when absent.
    DWORD GetParam(const char* pszName);
    // 0x644650: start the close timer 10: 10 s for "simple_msgbox_type" 4, 15 s for 8, else 30 s.
    void  StartAutoCloseTimer();

    // --- setters ---
    // 0x63B5B0: the window notified by the buttons (NULL: the parent); a target brings the box to
    // the top-level list.
    void  SetNotifyTarget(CGWnd* pTarget);
    // 0x63B980
    void  SetUserParams(DWORD dwParam1, DWORD dwParam2);
    // 0x63BD30
    void  SetUnitPrice(__int64 nUnitPrice) { m_nUnitPrice = nUnitPrice; }
    // 0x63C240: the value pair of button nIndex.
    void  SetButtonPair(int nIndex, DWORD dwValue1, DWORD dwValue2);
    // 0x63E6E0: the maximum quantity; hides the confirm-point controls.
    void  SetMaximumQuantity(int nMaximum);
    // 0x63BC00: the number shown in the third label.
    void  SetNumber(int nNumber);
    // 0x63BC80: input mode 2 shows the two quantity edits; 3 hides them (and the second pair).
    void  SetInputMode(int nMode);
    // 0x63BEA0: the layout values of the simple layout's text box.
    void  SetTextBoxLayout(int nLayoutValue1, int nLayoutValue2);
    // 0x63BD60: quantity * unit price, minus the discount (m_fDiscountRate).
    unsigned __int64 CalculateTotalPrice() const;
    // 0x63C1C0: the checked radio box of the mentor layout: 1 or 2, 0 for none.
    int   GetSelectedRadio();
    // 0x63D1C0: a copy of the typed text.
    LWString GetInputText() const { return m_wstrInputText; }

    // --- button handlers (message-map entries) ---
    // 0x63BFD0: OK: command 0x8074 to the target, hide.
    void  OnButtonOk();
    // 0x63BC50: same as OnButtonOk (numeric boxes).
    void  CancelNumericMessage();
    // 0x63BE30: command 0x8075 (no argument), hide.
    void  CancelStringMessage();
    // 0x63BE60: hide, then command 0x8076.
    void  CancelSecondNumericMessage();
    // 0x63BEE0: command 0x8077 with the payload window id (+0x914), hide.
    void  CancelPayloadMessage();
    // 0x63C190: command 0x8077, hide.
    void  OnButtonYes();
    // 0x63DDF0: copy the text of child 513 into the input text, command 0x8077 with 1.
    void  OnButtonYesText();
    // 0x6444C0: params["string"] = the input edit's text pointer; command 0x8075 with 1, hide.
    void  AcceptStringMessage();
    // 0x63C010: copy the selection value into the request and send command 0x8075 with 1 to the
    // interface's window 300 when it is not 0; hide.
    void  AcceptSelectionMessage();
    // 0x63C060 / 0x63C0C0: command 0x8075 with 0 to the interface's window 300, hide.
    void  CancelSelectionMessage();
    void  CancelSimpleSelectionMessage();
    // 0x63C090: command 0x8075 with 1 to the interface's window 300, hide.
    void  AcceptSimpleSelectionMessage();
    // 0x63C0F0 / 0x63C120: command 0x8075 with 0 to the interface's window 304, hide.
    void  OnButtonCancel();
    void  OnButtonCancel2();
    // 0x6434A0: request type 15 / 19 (param "type" 400 / 401) to the interface's window 304.
    void  ConfirmAction();
    // 0x643310: the typed count as request value, type 14 / 18 (param "type" 100 / 101).
    void  ConfirmNumericAction();
    // 0x63B8B0: the "no" answer (answer 0) per type: command 0x8077 to the parent (type 43), the
    // game handler with 0 (type 5, and every other type after a debug line), with 1 (type 14), or
    // command 0x8075 to the interface's window 301 (fortress aide / structure boxes).
    void  CancelMessageBox();
    // 0x63D7F0 / 0x63DCC0: in input mode 2 take the typed quantity (answer 0), else answer 1;
    // command 0x8074 with the answer, hide.
    void  AcceptNumericMessage();
    void  OnButtonOkWithNumber();
    // 0x63D920: take the divide count (child 17), hide, command 0x8076.
    void  AcceptSecondNumericMessage();
    // 0x63DA40 / 0x63DB90: the quantity edit's number plus / minus one (limited to the edit's
    // maximum / to 0), written back to the edit.
    void  OnNumberUp();
    void  OnNumberDown();
    // 0x641EB0: the alternate (third) button: answer 2, then per type: the quit process
    // (MSGBOX_NETOFF), the "default" function (MSGBOX_NO_ACCOUNT) or command 0x8077 (type 44).
    void  HandleAlternateAction();

    // --- layout builders (SwitchBoxType) ---
    void  CreateInformationLayout();        // 0x63E570 LAYOUT_INFORMATION "MsgBoxINIF"
    void  CreateStoreLayout();              // 0x63E700 LAYOUT_STORE "MsgBoxStore"
    void  CreateStoreMoneyLayout();         // 0x63E940 LAYOUT_STORE_MONEY "MsgBoxStoreMoney"
    void  CreateTextInputLayout();          // 0x63FF90 LAYOUT_INSERT_MSG "MsgBoxInsertMsg"
    void  CreateDivideCountLayout();        // 0x640020 LAYOUT_DIVIDE_COUNT "MsgBoxDivideCount"
    void  CreateStoreConfirmLayout();       // 0x640300 LAYOUT_STORE_CONFIRM "MsgBoxStoreConfirm"
    void  CreateCouponNumberLayout();       // 0x640210 LAYOUT_COUPON "MsgBoxInsertCouponNumber"
    void  CreateMentorMatchRegisterLayout();// 0x640660 LAYOUT_MENTOR "MentorMatchRegister"
    void  CreateSimpleLayout();             // 0x640120 LAYOUT_SIMPLE "MsgBoxSimple"
    void  CreateTaxModifyLayout();          // 0x640540 LAYOUT_TAX_MODIFY "MsgBoxTaxModify"
    void  CreateTaxLevyLayout();            // 0x640420 LAYOUT_TAX_LEVY "MsgBoxTaxLevy"
    void  CreateMakeItemLayout();           // 0x6405D0 LAYOUT_MAKE_ITEM "MsgBoxMakeItem"
    void  InitializeItemCancelDialog();     // 0x6433B0 LAYOUT_MAKE_ITEM_CANCEL "MsgBoxMakeItemCancel"

    // The plain function a MSGBOX_NO_ACCOUNT box runs from its alternate button (param "default").
    typedef void (*PFN_ACTION)();

    // Control layouts (SwitchBoxType, m_byLayout).
    enum
    {
        LAYOUT_NONE             = 0,
        LAYOUT_INFORMATION      = 1,
        LAYOUT_STORE            = 2,
        LAYOUT_STORE_MONEY      = 3,
        LAYOUT_INSERT_MSG       = 4,
        LAYOUT_DIVIDE_COUNT     = 5,
        LAYOUT_STORE_CONFIRM    = 6,
        LAYOUT_COUPON           = 7,
        LAYOUT_MENTOR           = 8,
        LAYOUT_SIMPLE           = 9,
        LAYOUT_TAX_MODIFY       = 10,
        LAYOUT_TAX_LEVY         = 11,
        LAYOUT_MAKE_ITEM        = 12,
        LAYOUT_MAKE_ITEM_CANCEL = 13,
    };

    // Message types of SetupMessageBox (m_nMsgType), named after their texts.
    enum
    {
        MSGBOX_NETOFF                 = 1,
        MSGBOX_NO_ACCOUNT             = 2,
        MSGBOX_REBIRTH                = 3,
        MSGBOX_SKILL_RESURRECTION     = 4,
        MSGBOX_SET_REBIRTH_POINT      = 5,
        MSGBOX_PARTY_PROPOSAL         = 6,
        MSGBOX_DEAL_ASK               = 7,
        MSGBOX_PARTY_PROPOSAL2        = 8,
        MSGBOX_SKILL_POINT_SHORT      = 9,
        MSGBOX_SKILL_POINT_RECOVER    = 10,
        MSGBOX_SKILL_POINT_RECOVER2   = 11,
        MSGBOX_REPAIR_ALL             = 12,
        MSGBOX_COS_CLEAN              = 13,
        MSGBOX_PARTYMATCH_JOIN        = 14,
        MSGBOX_GUILD_JOIN_REQUEST     = 15,
        MSGBOX_GUILD_NAME_CONFIRM     = 17,
        MSGBOX_GUILD_CREATE           = 18,
        MSGBOX_GUILD_BREAK            = 19,
        MSGBOX_GUILD_SECESSION        = 20,
        MSGBOX_GUILD_CREST_REGISTER   = 21,
        MSGBOX_GUILD_CREST_DELETE     = 22,
        MSGBOX_GUILD_NAME_GRANT       = 23,
        MSGBOX_UNION_CREST_REGISTER   = 24,
        MSGBOX_UNION_CREST_DELETE     = 25,
        MSGBOX_GUILD_CREST_DONE       = 26,
        MSGBOX_UNION_CREST_DONE       = 27,
        MSGBOX_GUILD_RECALL           = 28,
        MSGBOX_GUILD_ALLY_JOIN        = 29,
        MSGBOX_SILKMALL_ENTER         = 30,
        MSGBOX_SILKMALL_ITEM_USE      = 31,
        MSGBOX_SILKMALL_ITEM_CANCEL   = 32,
        MSGBOX_REVERSE_PORTAL         = 33,
        MSGBOX_FRIEND_CONCLUSION      = 34,
        MSGBOX_FRIEND_REQUEST         = 35,
        MSGBOX_REVERSE_PORTAL2        = 36,
        MSGBOX_FORT_GUARD_SET         = 37,
        MSGBOX_FORT_SUMMON_SET        = 38,
        MSGBOX_FORT_AIDE_REPAIR       = 39,
        MSGBOX_FORT_STRUCTURE         = 40,
        MSGBOX_FORT_STRUCTURE2        = 41,
        MSGBOX_FLAGWAR_JOIN           = 42,
        MSGBOX_HIDE_THIRD_BUTTON      = 43,
        MSGBOX_HIDE_BUTTONS           = 44,
        MSGBOX_NASRUN_START           = 45,
        MSGBOX_MAGIC_HOLE_GATE        = 46,
    };

    // Commands sent to the notify target (wParam = this box unless noted).
    enum
    {
        CMD_MSGBOX_OK       = 0x8074,
        CMD_MSGBOX_ANSWER   = 0x8075,
        CMD_MSGBOX_SECOND   = 0x8076,
        CMD_MSGBOX_YES      = 0x8077,
    };

    enum
    {
        CONTROL_TITLE       = 1000,
        CONTROL_DRAG_AREA   = 1001,
        CONTROL_EXTRA_TEXT  = 300,    // the CIFPML text created by some message types
        CONTROL_RETURN      = 203,    // the reverse-portal "return" button
        TIMER_CLOSE         = 10,
        LABEL_COUNT         = 5,
        LIST_ROW_COUNT      = 10,
        COUPON_EDIT_COUNT   = 4,
    };

    // The value pair of one button (SetButtonPair).
    struct SButtonPair
    {
        DWORD dwValue1;
        DWORD dwValue2;
    };

public:
    CClassLink<CIFMessageBox> m_link;   // +0x7B0 entry in the CIFMessageBox list (statics 0xEB5E2C..)
    CGWnd*        m_pNotifyTarget;      // +0x7C0 receiver of the button commands (NULL: the parent)
    CIFWnd*       m_pDragArea;          // +0x7C4 CIFDragableArea, child 1001
    CIFStatic*    m_pTitle;             // +0x7C8 CIFStatic, child 1000
    BYTE          m_byLayout;           // +0x7CC LAYOUT_* of SwitchBoxType
    BYTE          m_pad7CD[3];          // +0x7CD
    LHashMap<LString, DWORD>::Type m_params;   // +0x7D0 named parameters (SetParam / GetParam)
    BYTE          m_by7F8;              // +0x7F8 (second argument of the dead setter 0x63B610)
    BYTE          m_pad7F9[3];          // +0x7F9
    int           m_nInputMode;         // +0x7FC SetInputMode (ResetDialogState: 3)
    CIFButton*    m_pButtonOk;          // +0x800 first button of the layout
    CIFButton*    m_pButtonCancel;      // +0x804 second button
    CIFButton*    m_pButtonThird;       // +0x808 third button
    CIFButton*    m_pButtonReturn;      // +0x80C reverse-portal "return" button (child 203)
    CIFWnd*       m_pExtraText;         // +0x810 CIFPML text (child 300) of some message types
    CIFWnd*       m_pLayoutCtl814;      // +0x814 layout control (store 12, divide 11, confirm 73)
    CIFWnd*       m_pLayoutCtl818;      // +0x818 layout control (store 1, divide 12, confirm 79)
    LWString      m_wstrName;           // +0x81C name / text argument of the message (%s)
    int           m_nMsgType;           // +0x838 MSGBOX_* (-1 for an unknown type)
    int           m_nAnswer;            // +0x83C answer: 1 yes, 0 no, 2 alternate, 3 toggle
    CIFStatic*    m_apLabel[LABEL_COUNT];   // +0x840 the text lines of the layout
    DWORD         m_dwTargetId;         // +0x854 object id of the message (guild join request)
    int           m_nNumber;            // +0x858 number shown in the third label (SetNumber)
    CIFWnd*       m_pConfirmPoint;      // +0x85C "ConfirmPoint" child 400 (ShowConfirmPoint)
    DWORD         m_dw860;              // +0x860
    DWORD         m_dw864;              // +0x864
    DWORD         m_dw868;              // +0x868 (store layouts: 0)
    DWORD         m_dw86C;              // +0x86C (store layouts: 0)
    __int64       m_nUnitPrice;         // +0x870 SetUnitPrice
    DWORD         m_dw878;              // +0x878 copied into the request by ConfirmAction
    CIFWnd*       m_pStoreCtl87C;       // +0x87C store layouts: child 9
    CIFStatic*    m_pTotalLabel;        // +0x880 store layouts: child 2, the total / number
    DWORD         m_dw884;              // +0x884
    CIFStatic*    m_pQuantityEdit;      // +0x888 CIFEdit, store child 3 / store-confirm 80: the quantity
    CIFWnd*       m_pStoreCtl88C;       // +0x88C store child 4
    CIFWnd*       m_pStoreCtl890;       // +0x890 store-confirm child 75
    CIFWnd*       m_pStoreCtl894;       // +0x894 store-confirm child 77
    CIFWnd*       m_pStoreCtl898;       // +0x898 store child 8, store-confirm 86
    CIFWnd*       m_pStoreCtl89C;       // +0x89C store child 7, store-confirm 87
    CIFWnd*       m_pStoreCtl8A0;       // +0x8A0 store child 52
    CIFWnd*       m_pStoreCtl8A4;       // +0x8A4 store child 50
    DWORD         m_dw8A8;              // +0x8A8
    CIFStatic*    m_pSecondEdit;        // +0x8AC CIFEdit, store-money child 11: the second value
    CIFStatic*    m_pMaximumEdit;       // +0x8B0 CIFEdit, store child 51: limits the maximum
    DWORD         m_dw8B4;              // +0x8B4
    __int64       m_nQuantity;          // +0x8B8 the typed quantity (SetVisible: 1)
    __int64       m_nSecondValue;       // +0x8C0 the second typed value
    __int64       m_nSelectionValue;    // +0x8C8 the typed value of the tax-levy layout
    DWORD         m_dw8D0;              // +0x8D0
    int           m_nTotalMode;         // +0x8D4 what UpdateChildrenAndOrder shows in the total label
    BYTE          m_by8D8;              // +0x8D8
    BYTE          m_pad8D9[3];          // +0x8D9
    DWORD         m_dw8DC;              // +0x8DC
    __int64       m_nMaximumQuantity;   // +0x8E0 SetMaximumQuantity
    DWORD         m_dwUserParam1;       // +0x8E8 SetUserParams
    DWORD         m_dwUserParam2;       // +0x8EC
    BYTE          m_by8F0;              // +0x8F0 (OnCreate: 0)
    BYTE          m_pad8F1[3];          // +0x8F1
    CIFWnd*       m_pInsertCtl8F4;      // +0x8F4 insert-msg child 10
    CIFStatic*    m_pInputEdit;         // +0x8F8 CIFEdit: insert-msg 15, tax-levy 94, make-item 111
    DWORD         m_dw8FC;              // +0x8FC
    CIFWnd*       m_pDivideCtl900;      // +0x900 divide child 17
    CIFWnd*       m_pDivideCtl904;      // +0x904 divide child 15
    BYTE          m_by908;              // +0x908
    BYTE          m_pad909[3];          // +0x909
    CIFListCtrl*  m_pTextBox;           // +0x90C CIFTextBox (a CIFListCtrl) of the simple layout, child 251
    DWORD         m_dw910;              // +0x910
    DWORD         m_dwPayloadWndId;     // +0x914 wParam of CancelPayloadMessage
    CIFStatic*    m_apCouponEdit[COUPON_EDIT_COUNT];   // +0x918 CIFEdit, coupon children 325..328
    LString       m_astrLabels[4];      // +0x928
    DWORD         m_adw998[4];          // +0x998 .. +0x9A7 (ResetDialogState: 0)
    SUIEventInfo  m_request;            // +0x9A8 request sent by the confirm handlers
    CIFWnd*       m_pTaxCtlA90;         // +0xA90 tax-modify 104 / make-item 114 / item-cancel 124
    CIFWnd*       m_pTaxCtlA94;         // +0xA94 tax-modify 105
    CIFWnd*       m_pTaxCtlA98;         // +0xA98 tax-modify 106
    DWORD         m_dwA9C;              // +0xA9C
    DWORD         m_dwAA0;              // +0xAA0
    CIFWnd*       m_pMakeItemCtlAA4;    // +0xAA4 make-item 115 / item-cancel 125
    DWORD         m_dwAA8;              // +0xAA8
    CIFStatic*    m_pMentorEdit;        // +0xAAC CIFEdit, mentor child 513
    CIFWnd*       m_pMentorRadio1;      // +0xAB0 CIFCheckBox, mentor child 507
    CIFWnd*       m_pMentorRadio2;      // +0xAB4 CIFCheckBox, mentor child 508
    LWString      m_wstrInputText;      // +0xAB8 the typed text (OnButtonYesText / GetInputText)
    DWORD         m_dwRequestParam1;    // +0xAD4 party-match join request: record +0x2C
    DWORD         m_dwRequestParam2;    // +0xAD8 party-match join request: record +0x30
    DWORD         m_dwADC;              // +0xADC
    SButtonPair   m_aButtonPairs[LIST_ROW_COUNT];       // +0xAE0 SetButtonPair
    LWString      m_awstrRowTexts[LIST_ROW_COUNT];      // +0xB30
    CIFStatic*    m_apRowValue[LIST_ROW_COUNT];         // +0xC48 store rows: value labels 190..199
    CIFStatic*    m_apRowName[LIST_ROW_COUNT];          // +0xC70 store rows: name labels 180..189
    float         m_fDiscountRate;      // +0xC98 CalculateTotalPrice: total * (1 - rate)
    DWORD         m_dwC9C;              // +0xC9C

private:
    CIFMessageBox(const CIFMessageBox&);            // not defined
    CIFMessageBox& operator=(const CIFMessageBox&); // not defined
};

C_ASSERT(sizeof(CIFMessageBox) == 0xCA0);
C_ASSERT(sizeof(CClassLink<CIFMessageBox>) == 0x10);
C_ASSERT(sizeof(LHashMap<LString, DWORD>::Type) == 0x28);
C_ASSERT(offsetof(CIFMessageBox, m_link)            == 0x7B0);
C_ASSERT(offsetof(CIFMessageBox, m_pNotifyTarget)   == 0x7C0);
C_ASSERT(offsetof(CIFMessageBox, m_pTitle)          == 0x7C8);
C_ASSERT(offsetof(CIFMessageBox, m_byLayout)        == 0x7CC);
C_ASSERT(offsetof(CIFMessageBox, m_params)          == 0x7D0);
C_ASSERT(offsetof(CIFMessageBox, m_by7F8)           == 0x7F8);
C_ASSERT(offsetof(CIFMessageBox, m_nInputMode)      == 0x7FC);
C_ASSERT(offsetof(CIFMessageBox, m_pButtonOk)       == 0x800);
C_ASSERT(offsetof(CIFMessageBox, m_pExtraText)      == 0x810);
C_ASSERT(offsetof(CIFMessageBox, m_wstrName)        == 0x81C);
C_ASSERT(offsetof(CIFMessageBox, m_nMsgType)        == 0x838);
C_ASSERT(offsetof(CIFMessageBox, m_nAnswer)         == 0x83C);
C_ASSERT(offsetof(CIFMessageBox, m_apLabel)         == 0x840);
C_ASSERT(offsetof(CIFMessageBox, m_dwTargetId)      == 0x854);
C_ASSERT(offsetof(CIFMessageBox, m_pConfirmPoint)   == 0x85C);
C_ASSERT(offsetof(CIFMessageBox, m_nUnitPrice)      == 0x870);
C_ASSERT(offsetof(CIFMessageBox, m_dw878)           == 0x878);
C_ASSERT(offsetof(CIFMessageBox, m_pTotalLabel)     == 0x880);
C_ASSERT(offsetof(CIFMessageBox, m_pQuantityEdit)   == 0x888);
C_ASSERT(offsetof(CIFMessageBox, m_pSecondEdit)     == 0x8AC);
C_ASSERT(offsetof(CIFMessageBox, m_nQuantity)       == 0x8B8);
C_ASSERT(offsetof(CIFMessageBox, m_nSelectionValue) == 0x8C8);
C_ASSERT(offsetof(CIFMessageBox, m_nTotalMode)      == 0x8D4);
C_ASSERT(offsetof(CIFMessageBox, m_nMaximumQuantity)== 0x8E0);
C_ASSERT(offsetof(CIFMessageBox, m_dwUserParam1)    == 0x8E8);
C_ASSERT(offsetof(CIFMessageBox, m_by8F0)           == 0x8F0);
C_ASSERT(offsetof(CIFMessageBox, m_pInputEdit)      == 0x8F8);
C_ASSERT(offsetof(CIFMessageBox, m_pTextBox)        == 0x90C);
C_ASSERT(offsetof(CIFMessageBox, m_dwPayloadWndId)  == 0x914);
C_ASSERT(offsetof(CIFMessageBox, m_apCouponEdit)    == 0x918);
C_ASSERT(offsetof(CIFMessageBox, m_astrLabels)      == 0x928);
C_ASSERT(offsetof(CIFMessageBox, m_adw998)          == 0x998);
C_ASSERT(offsetof(CIFMessageBox, m_request)         == 0x9A8);
C_ASSERT(offsetof(CIFMessageBox, m_pTaxCtlA90)      == 0xA90);
C_ASSERT(offsetof(CIFMessageBox, m_pMakeItemCtlAA4) == 0xAA4);
C_ASSERT(offsetof(CIFMessageBox, m_pMentorEdit)     == 0xAAC);
C_ASSERT(offsetof(CIFMessageBox, m_wstrInputText)   == 0xAB8);
C_ASSERT(offsetof(CIFMessageBox, m_dwRequestParam1) == 0xAD4);
C_ASSERT(offsetof(CIFMessageBox, m_aButtonPairs)    == 0xAE0);
C_ASSERT(offsetof(CIFMessageBox, m_awstrRowTexts)   == 0xB30);
C_ASSERT(offsetof(CIFMessageBox, m_apRowValue)      == 0xC48);
C_ASSERT(offsetof(CIFMessageBox, m_apRowName)       == 0xC70);
C_ASSERT(offsetof(CIFMessageBox, m_fDiscountRate)   == 0xC98);

// 0x00EE95A0: the CIFMessageBox runtime-class record (defined in CIFMessageBox.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFMessageBoxRuntimeClass;
