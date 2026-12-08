#pragma once

#include "ServerFramework/Win32Dialog.h"
#include "ItemUtil.h"

class CCharItemWindow : public ServerFramework::CWin32Dialog
{
public:
    virtual ~CCharItemWindow();

    bool Create(HINSTANCE instance, HWND parent);
    void Destroy();
    void ResetControls();
    void OnQueryReply(ServerFramework::CMassiveMsg& message);
    void OnUpdateReply(ServerFramework::CMassiveMsg& message);

private:
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnQuery(WPARAM, LPARAM);
    LRESULT OnClear(WPARAM, LPARAM);
    LRESULT OnNotify(WPARAM, LPARAM);
    void EnableQuery(bool enabled);
    void OnContextMenu();
    void AddItem();
    void UpdateItem(const UserEditItemRecord& item, BYTE operation);
    UserEditItemStorage GetStorage();

    UserEditItemList m_items;
    WORD m_shard;
    BYTE m_operation;
    UserEditItemRecord m_pendingItem;
};
