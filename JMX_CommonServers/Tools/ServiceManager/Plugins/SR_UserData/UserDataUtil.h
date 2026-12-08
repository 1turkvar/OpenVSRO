#pragma once

#include <windows.h>
#include <string>
#include <vector>

#include "ServerFramework/Win32Dialog.h"

#include "Tools/ServiceManager/Framework/ISMPlugin.h"

// What CreatePlugin (0x1000E250) keeps of sPluginCreateInfo (g_pfnSMLog is 0x100BF3A8 and
// g_pBSNet, pNet->GetNetEngine(), 0x100BF3AC). Defined in SR_UserData.cpp.
extern ISMServerArchitecture*   g_pSMArch;      // 0x100BF3A0
extern ISMNet*                  g_pSMNet;       // 0x100BF3A4
extern sSMCSetting*             g_pSMSetting;   // 0x100BF3B0  never used

// The opcodes of the plugin. Every request is a 0x7203 message to the division manager with
// WORD CERT_SHARD::wManagerID (the shard's SR_ShardManager) and WORD inner opcode, followed by
// the request; the answers are massive messages relayed back with the inner answer opcode.
enum
{
    UD_RELAY                = 0x7203,   // to the division manager: relay to a body
    UD_ITEM_LOG_REQUEST     = 0x4001,   // history of an item serial (answer 0x8001 not handled)
    UD_CHARACTER_REQUEST    = 0x4002,   // BYTE kind, the data of a character
    UD_USER_REQUEST         = 0x4008,   // BYTE kind, the users and characters
    UD_RANKING_REQUEST      = 0x400C,   // BYTE job, BYTE kind of the trijob ranking
    UD_SIEGE_REQUEST        = 0x4010,   // the siege fortress data
    UD_CHARACTER_RESPONSE   = 0x8002,
    UD_USER_RESPONSE        = 0x8008,
    UD_RANKING_RESPONSE     = 0x800C,
    UD_SIEGE_RESPONSE       = 0x8010,
    UD_BODY_STATE           = 0xB203,   // the division manager could not relay the request

    // Controls shared by the query pages (resource.h).
    UD_QUERY                = 1001,     // "Query"
    UD_NAME                 = 1044,     // name edit
    UD_SHARD                = 1045,     // shard combo
};

struct UserDataColumn
{
    const char* title;
    int width;
};

extern const UserDataColumn g_itemColumns[5];

void UserDataAddComboEntry(HWND combo, LPARAM value, const char* text);
void UserDataFillShards(HWND combo);
LPARAM UserDataSelection(HWND combo);
const char* UserDataShardName(const CERT_SHARD* shard);
HWND UserDataSetupList(ServerFramework::CWin32Dialog& page, int control, BYTE anchor,
                       DWORD style, const UserDataColumn* columns, size_t count);
CMsg* UserDataBeginRelay(const CERT_SHARD* shard, WORD opcode);
LRESULT UserDataLayout(ServerFramework::CWin32Dialog& page);
void UserDataEnableQuery(ServerFramework::CWin32Dialog& page, int input, bool enable,
                         bool withShard = true);
bool UserDataQueryName(ServerFramework::CWin32Dialog& page, int input, BYTE selector,
                       const char* missing, const char* tooLong);

int UserDataAppendRow(HWND list, LPARAM data = 0);
void UserDataReadItems(HWND list, ServerFramework::CMassiveMsg& message, BYTE selector,
                       std::vector<__int64>& serials);

void UserDataReadBytes(ServerFramework::CMassiveMsg& message, void* dst, size_t length);

template <class T>
void UserDataRead(ServerFramework::CMassiveMsg& message, T& value)
{
    UserDataReadBytes(message, &value, sizeof(value));
}

void UserDataReadText(ServerFramework::CMassiveMsg& message, std::string& text);

LRESULT UserDataItemNotification(ServerFramework::CWin32Dialog& page, HWND list,
                                 LPARAM notification);
