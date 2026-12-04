#pragma once

#include <windows.h>          // BYTE, DWORD, WORD, MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap / LList / LWString
#include "CPSOuterInterface.h"
#include "SUdpPingClientView.h"

class CIFWnd;

// CPSTitle (RTTI .?AVCPSTitle@@, vftable 0xDD92BC, 41 slots, sizeof 0x1C8 -- the factory CreateObject
// 0x86D070 allocates 456 bytes). Direct base CPSOuterInterface at +0 (nonvirtual). The title / login
// screen (layout resinfo\pstitle.txt): the intro camera flies over the world region behind the title
// (CPSLogo prepared it), then the login form shows (state 1). The shard (server) list comes from the
// gateway (0x6101 -> 0xA101, delivered by the network layer as notification 0xFF2), the ping servers
// (0x6106 -> 0xA106) are probed over UDP and their latency shown in the list, the login result comes
// as notification 0xFF3; an accepted login switches to CPSCharacterSelect (entry mode 0).
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0x86CEF0 GetClassMetadataAddress      1 0x86CF00 GetClassMetadataValue    2 0x86D050 ~CPSTitle
//   3 0x864800 GetSharedDispatchMetadata (the message map 0xDD8A68)
//  [4 CObjChild]                            5 0x864D40 OnTimer (the block-detail popup timer)
//   6 0x86BFC0 ReturnZeroForArgument (ProcessPacket)
//  [7..9 CGWndBase]
//  10 0x86B190 OnCreate                    11 0x864810 OnDestroy (world option 23, intro movie)
//  12 0x8691B0 UpdateChildrenAndOrder (Update)
//  13 0x869430 DispatchEnabledPhases (Render: the base, then the world)
//  [14..16 CGWnd]
//  17 0x8658C0 DispatchInputTree (a click skips the intro camera)
//  [18..37 CGWndBase / CGWnd]  [38, 39 CProcess]  [40 CPSOuterInterface::ShowQuitDialog]
//
// Message map 0xDD8A68 {base 0xE08E2C, entries 0xEC34E0; filled by the dynamic initializer 0xD75890}:
//   command (control) 57 -> UpdateSelectedChannel     58 -> SelectFirstChannel      59 -> SelectSecondChannel
//   46 -> ShowChannelSelection   44 -> OnServerListOpen   55 -> OnServerListClose   11 -> SubmitLogin
//   12 -> OnQuitClicked          56 -> ConfirmServerSelection                        800 -> OnBlockDetailClicked
//   WM_CHAR -> HandleKey         0x8064 -> HandleLoginConfirmation
//   notify 0x806D from 51 -> OnServerListRowNotify   0x806E from 51 -> HandleServerSelection
//   notify 0x806B from 54 -> OnServerSliderScrolled  0x806B from 76 -> OnUnitySliderScrolled
//   (entry 16, command 41 code 2, has no handler)
class CPSTitle : public CPSOuterInterface
{
public:
    // A ping server of the gateway's 0xA106 list (value of m_pingServers, 40 bytes; key = its id).
    struct SPingServer
    {
        WORD     wIndex;          // +0x00 position in the 0xA106 list (also the UDP endpoint id)
        DWORD    dwLatency;       // +0x04 (written by the ping reply handler; PART B)
        LWString strLatency;      // +0x08 latency text shown in the server list ("N/A" until a reply)
        DWORD    dwRefreshStamp;  // +0x24 m_dwPingStamp of the last ping round
    };

    // A shard of the gateway's server list (element of m_servers, 72 bytes; filled by
    // PopulateServerList from the 0xA101 list -- field meanings beyond the layout are PART B's).
    struct SServerEntry
    {
        WORD     wShardId;        // +0x00
        LWString strName;         // +0x04
        WORD     wCurrentUsers;   // +0x20
        WORD     wMaxUsers;       // +0x22
        BYTE     bOnline;         // +0x24
        BYTE     byFarmId;        // +0x25
        BYTE     reserved_26[2];  // +0x26
        BYTE     byField28;       // +0x28
        BYTE     reserved_29[3];  // +0x29
        LWString strDisplayName;  // +0x2C
    };

    // The notification parameter of the list / slider messages (0x806B / 0x806D): +0x0C the row or the
    // position.
    struct SControlNotify
    {
        DWORD reserved_00[3];     // +0x00
        int   nValue;             // +0x0C
    };

public:
    // slot 0 (0x86CEF0): return the CPSTitle runtime-class record (0x00EEDBC4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x86CF00): return the record's +0x0C dword (0x00EEDBD0, its base-class link).
    virtual int GetClassMetadataValue();
    // slot 2: real destructor body 0x86CD60; scalar deleting thunk 0x86D050 is compiler-emitted and
    // frees through MemCacheFree.
    virtual ~CPSTitle();
    // slot 3 (0x864800): the CPSTitle message map (0xDD8A68).
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x864D40): CPSOuterInterface::OnTimer, then TIMER_BLOCK_DETAIL hides the block-detail
    // popup and stops.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 6 (0x86BFC0): ProcessPacket: the gateway notifications 0xFF1 (connect result), 0xFF2 (shard
    // list), 0xFF3 (login result), 0xFFC (notice), 0x1002 / 0x1003 (the confirmation code box), and the
    // ping server list 0xA106. [PART B]
    virtual int ReturnZeroForArgument(void* pMsg);
    // slot 10 (0x86B190): build the screen (layouts Title / Login / Server / Slider / Channel /
    // ChannelList / Validate [/ UnityServer / Unity_Slider]), request the lists, start the intro
    // camera. [PART B]
    virtual char OnCreate(int nParam);
    // slot 11 (0x864810): world option 23 back on, release the intro movie; 1.
    virtual char OnDestroy();
    // slot 12 (0x8691B0): Update: the base update; the ping rounds (every 3 s while connected); the
    // shard list refresh (every 5 s while the server list is shown); the login cooldown; the intro
    // camera into the main frame's camera; the world around it; the login form once the intro
    // camera finished; the unity-server slider; the intro movie.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x869430): Render: the base render, z-buffer on, the world.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x8658C0): a left click during the intro camera (state 0) shows the login form at once.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x86CF10: CPSOuterInterface ctor, the empty containers and strings, the ping client, ping stamp 1,
    // world option 8 = 2, no popup.
    CPSTitle();

    // 0x86D070: factory create entry: MemCacheAlloc(0x1C8) + ctor; NULL when the allocation fails.
    static CPSTitle* CreateObject();
    // 0x864720: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CPSTitle* pObject);

    // 0x864840: remember bRequested, send the shard list request (0x6101) and restart the 5 s refresh
    // timer.
    void RequestServerList(BYTE bRequested);

    // --- message-map handlers ---
    // 0x864C80 (command 44): SetServerListVisible(1, 0).
    void OnServerListOpen();
    // 0x864CA0 (command 55): SetServerListVisible(0, 0).
    void OnServerListClose();
    // 0x864C90 (command 12): switch to CPSQuit.
    void OnQuitClicked();
    // 0x869460 (command 11): RequestLogin when the login form is up (state 1) and no login is pending.
    void SubmitLogin();
    // 0x865210 (message 0x8064): in state 3 a confirmation from control 13 enters CPSCharacterSelect
    // (entry mode 0); one input lock is released either way. 0.
    int HandleLoginConfirmation(int wParam, int lParam);
    // 0x864CB0 (notify 0x806D from the server list 51): select the row.
    int OnServerListRowNotify(const SControlNotify* pNotify, int nUnused);
    // 0x864CE0 (notify 0x806B from the slider 54): scroll the server list 51 to the row.
    int OnServerSliderScrolled(const SControlNotify* pNotify, int nUnused);
    // 0x864D10 (notify 0x806B from the slider 76): move the unity-server scroll bar 71.
    int OnUnitySliderScrolled(const SControlNotify* pNotify, int nUnused);

    // --- PART B (declared, bodies pending) ---
    void SetServerListVisible(BYTE bShow, BYTE bParam2);           // 0x864870
    void UpdateSelectedChannel();                                  // 0x865490 (command 57)
    void ShowLoginForm();                                          // 0x865630
    void ShowChannelSelection();                                   // 0x865750 (command 46)
    void SelectServer();                                           // 0x865B10
    void OnBlockDetailClicked();                                   // 0x865CC0 (command 800; index OpenRegistrationPage)
    void LayoutLoginControls();                                    // 0x866760
    void SelectFirstChannel();                                     // 0x866D90 (command 58)
    void SelectSecondChannel();                                    // 0x866E20 (command 59)
    void ConfirmServerSelection();                                 // 0x866EB0 (command 56)
    int  HandleServerSelection(int wParam, int lParam);            // 0x866F80 (notify 0x806E from 51)
    bool LoadServerList(const char* pszPath);                      // 0x867930 (event\unity_server.txt)
    void RequestLogin();                                           // 0x8688F0
    int  UpdateServerStatus(int wParam, int lParam);               // 0x869480 (ping reply, window message 1174)
    void ResetLoginView();                                         // 0x869B50
    void PopulateServerList();                                     // 0x869CD0
    int  HandleKey(UINT nChar, UINT nRepeat, UINT nFlags);         // 0x86AE50 (WM_CHAR)

    enum
    {
        TIMER_BLOCK_DETAIL          = 801,      // hides the block-detail popup after 15 s
        PING_INTERVAL_SEC           = 3,
        SERVER_LIST_REFRESH_SEC     = 5,
        PING_ALL_ENDPOINTS          = 0xFFFF,
        CONTROL_SERVER_LIST_WINDOW  = 10,       // the "Server" layout (shard list window)
        CONTROL_LOGIN_CONFIRM       = 13,
        CONTROL_SERVER_LIST         = 51,       // CIFOListCtrl
        CONTROL_UNITY_SCROLL        = 71,       // CIFScrollBar of the unity-server window
        CONTROL_UNITY_SLIDER        = 76,       // CIFSliderCtrl
        WORLD_OPTION_TITLE          = 8,
        WORLD_OPTION_LOD            = 23,
        STATE_INTRO                 = 0,
        STATE_LOGIN                 = 1,
        STATE_LOGIN_CONFIRM         = 3,
    };

public:
    LMap<LWString, DWORD>::Type m_unusedNameMap;   // +0x10C  only constructed / destroyed (48-byte nodes)
    BYTE                 m_bChannelListShown;      // +0x118  ShowChannelSelection 1, UpdateSelectedChannel 0
    BYTE                 reserved_119[3];          // +0x119
    LWString             m_strSelectedChannel;     // +0x11C  (OnCreate: UILM_STT_CHANNEL_01; text of control 45)
    BYTE                 m_bServerListReceived;    // +0x138  PopulateServerList sets it
    BYTE                 m_bServerListRequested;   // +0x139  RequestServerList; PopulateServerList clears it
    BYTE                 m_bServerListPending;     // +0x13A  SetServerListVisible tests / clears it
    BYTE                 reserved_13B;             // +0x13B
    float                m_fServerListRefresh;     // +0x13C  seconds to the next shard list request
    float                m_fPingTimer;             // +0x140  seconds to the next ping round
    float                m_fLoginCooldown;         // +0x144  > 0 blocks RequestLogin
    SUdpPingClientView   m_pingClient;             // +0x148  CUdpPingClient (unported)
    LMap<DWORD, SPingServer>::Type m_pingServers;  // +0x184  ping servers by id (60-byte nodes)
    DWORD                m_dwPingStamp;            // +0x190  ping round counter (starts at 1)
    LWString             m_strBlockLink;           // +0x194  UIO_MSG_ERROR_ACCOUNT_BLOCK_LINK (the block-detail link)
    LList<SServerEntry>::Type m_servers;           // +0x1B0  the shard list (80-byte nodes)
    CIFWnd*              m_pBlockDetailWnd;        // +0x1BC  "[Block Detail]" popup (control 800)
    BYTE                 m_bBlockLinkOpened;       // +0x1C0  OnBlockDetailClicked ran
    BYTE                 m_bLoginPending;          // +0x1C1  a login / confirmation is in flight
    BYTE                 reserved_1C2[6];          // +0x1C2

private:
    CIFWnd* FindControl(int nControlId);   // m_resource.FindValueByKey(nControlId, 1) (inline)

    CPSTitle(const CPSTitle&);              // not defined
    CPSTitle& operator=(const CPSTitle&);   // not defined
};

// 0x00EEDBC4: the CPSTitle runtime-class record (registered at 0xD75860: "CPSTitle", sizeof 0x1C8, base
// CPSOuterInterface; defined with the class registration).
extern SGWndRuntimeClass g_CPSTitleRuntimeClass;

C_ASSERT(sizeof(CPSTitle::SPingServer) == 0x28);
C_ASSERT(offsetof(CPSTitle::SPingServer, strLatency)     == 0x08);
C_ASSERT(offsetof(CPSTitle::SPingServer, dwRefreshStamp) == 0x24);
C_ASSERT(sizeof(CPSTitle::SServerEntry) == 0x48);
C_ASSERT(offsetof(CPSTitle::SServerEntry, strName)        == 0x04);
C_ASSERT(offsetof(CPSTitle::SServerEntry, wCurrentUsers)  == 0x20);
C_ASSERT(offsetof(CPSTitle::SServerEntry, byField28)      == 0x28);
C_ASSERT(offsetof(CPSTitle::SServerEntry, strDisplayName) == 0x2C);
C_ASSERT(offsetof(CPSTitle::SControlNotify, nValue) == 0x0C);

C_ASSERT(sizeof(CPSTitle) == 0x1C8);
C_ASSERT(offsetof(CPSTitle, m_unusedNameMap)        == 0x10C);
C_ASSERT(offsetof(CPSTitle, m_bChannelListShown)    == 0x118);
C_ASSERT(offsetof(CPSTitle, m_strSelectedChannel)   == 0x11C);
C_ASSERT(offsetof(CPSTitle, m_bServerListReceived)  == 0x138);
C_ASSERT(offsetof(CPSTitle, m_bServerListRequested) == 0x139);
C_ASSERT(offsetof(CPSTitle, m_bServerListPending)   == 0x13A);
C_ASSERT(offsetof(CPSTitle, m_fServerListRefresh)   == 0x13C);
C_ASSERT(offsetof(CPSTitle, m_fPingTimer)           == 0x140);
C_ASSERT(offsetof(CPSTitle, m_fLoginCooldown)       == 0x144);
C_ASSERT(offsetof(CPSTitle, m_pingClient)           == 0x148);
C_ASSERT(offsetof(CPSTitle, m_pingServers)          == 0x184);
C_ASSERT(offsetof(CPSTitle, m_dwPingStamp)          == 0x190);
C_ASSERT(offsetof(CPSTitle, m_strBlockLink)         == 0x194);
C_ASSERT(offsetof(CPSTitle, m_servers)              == 0x1B0);
C_ASSERT(offsetof(CPSTitle, m_pBlockDetailWnd)      == 0x1BC);
C_ASSERT(offsetof(CPSTitle, m_bBlockLinkOpened)     == 0x1C0);
C_ASSERT(offsetof(CPSTitle, m_bLoginPending)        == 0x1C1);
