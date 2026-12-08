#pragma once

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework { class CMassiveMsg; }

// Página "Occupation Nick" (diálogo 118): apodo de ocupación (Nickname16 de _Char).
class CTrijobNickWindow : public ServerFramework::CWin32Dialog
{
public:
    CTrijobNickWindow();
    virtual ~CTrijobNickWindow();

    bool Create(HINSTANCE instance, HWND parent);
    void Destroy();
    void ResetControls();
    void OnQueryReply(ServerFramework::CMassiveMsg& message);
    void OnUpdateReply(ServerFramework::CMassiveMsg& message);

private:
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnQuery(WPARAM, LPARAM);
    LRESULT OnUpdate(WPARAM, LPARAM);
    LRESULT OnClear(WPARAM, LPARAM);
    void EnableQuery(bool enabled);
    void EnableUpdate(bool enabled);

    HWND m_shards;              // +124
    WORD m_shard;               // +128
    std::string m_character;    // +132
    std::string m_nickname;     // +160
};
