#pragma once

#include "ServerFramework/Win32Dialog.h"
#include <vector>
#include "ItemRecord.h"

struct RefObjItem;
// Diálogo modal de edición de un objeto (plantilla 108, vtable 0x100B9BD4, 19 ranuras). Lo abren
// Char Item (0x100130C0, 0x10013490) y Guild Item (0x1001E250, 0x1001E610): copian la fila en
// m_item, fijan m_hInstance y m_hParent de la página, llaman a DoModal() y, con IDOK, envían la
// fila editada entera.
class CItemEditDlg : public ServerFramework::CWin32Dialog
{
public:
    CItemEditDlg();                                             // 0x100110E0
    virtual ~CItemEditDlg();                                    // 0 (0x100111B0)

    virtual LRESULT OnInitDialog(WPARAM wParam, LPARAM lParam); // 2 (0x10024610)
    virtual LRESULT OnOK(WPARAM wParam, LPARAM lParam);         // 3 (0x100248A0)
    virtual LRESULT Refresh(WPARAM wParam, LPARAM lParam);      // 18 (0x10024860)

public:
    UserEditItemRecord m_item;                                  // +124

private:
    LRESULT ValidateEnhancement(WPARAM, LPARAM);
    LRESULT ValidateVariance(WPARAM, LPARAM);
    LRESULT ValidateMagic(WPARAM, LPARAM);
    LRESULT ValidateCount(WPARAM, LPARAM);
    LRESULT ApplyVariance(WPARAM, LPARAM);
    LRESULT OnNotify(WPARAM, LPARAM);
    void ShowBasicFields();
    void ShowVariance();
    void ShowMagic();
    void EnableStage(unsigned stage);
    void UpdateMaximum();
    void EditVariance(int command, int slot);
    void EditMagic(int command, int slot);

    HWND m_variances;
    HWND m_magic;
    const RefObjItem* m_reference;
    unsigned __int64 m_varianceBits;
    std::vector<UserEditMagicOption> m_options;
};
