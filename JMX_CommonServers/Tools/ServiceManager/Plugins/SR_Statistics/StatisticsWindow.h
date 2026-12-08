#pragma once

#include "ServerFramework/Win32Dialog.h"
#include "StatisticsRefData.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class CStatisticsWindow : public ServerFramework::CWin32Dialog
{
public:
    CStatisticsWindow();
    virtual ~CStatisticsWindow();

    bool Create(HINSTANCE hInstance);
    void ReleaseReferenceData();
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

private:
    LRESULT OnSize(WPARAM wParam, LPARAM lParam);
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);
    LRESULT OnTargetChanged(WPARAM wParam, LPARAM lParam);
    LRESULT OnCopy(WPARAM wParam, LPARAM lParam);
    LRESULT OnCustomDraw(WPARAM wParam, LPARAM lParam);
    void SetQueryEnabled(bool bEnabled);
    void ShowTargetControls(BYTE byTarget);
    void ReadReply(ServerFramework::CMassiveMsg& reply);
    void ResetColumns(BYTE byTarget);

    HWND m_hShard;
    HWND m_hTarget;
    HWND m_hList;
    int m_nColumns;
    CStatisticsRefData m_ReferenceData;
};
