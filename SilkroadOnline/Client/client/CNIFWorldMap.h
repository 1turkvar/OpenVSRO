#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString, LList, LSet, LVector
#include "CNIFMainFrame.h"
#include "SIFVertex.h"
#include <d3dx9math.h>   // D3DXVECTOR3

struct SGWndRuntimeClass;
struct IDirect3DTexture9;
class CNIFButton;
class CIFMessageBox;
class CNIFWorldMapGuide;
class CWorldMapGuideData;
class CWorldMap_DungeonMapInfo;
class CWorldMap_MapInfo;
class CWorldMap_InstanceInfo;
struct SMapOverlay;           // 0x160 (ctor 0x6125E0, dtor 0x612800): a text label / texture quad of the map
struct SMapMarker;            // (dtor 0x6127A0): a marker (name, icon path, flags)
struct SCustomMapTile;        // 0x28 (ctor 0x612210): a tile of a custom map picture

// SMapQuad: four pre-transformed vertices drawn as a triangle fan (DrawPrimitiveUP, 2 primitives).
struct SMapQuad
{
    SIFVertex aVertices[4];
};
C_ASSERT(sizeof(SMapQuad) == 0x60);

// CNIFWorldMap (RTTI .?AVCNIFWorldMap@@, sriflib; source NIFWorldMap.cpp): the world map window
// (NIF 28): the world overview (33 x 11 tiles map_world_<x>x<z>.ddj), the local maps, the dungeon maps
// (32 x 32 tiles), a custom map picture, the markers (player, party, quest NPCs, hunting points,
// fortresses, destinations, guild marks), the overlays and the guide panel (CNIFWorldMapGuide).
// sizeof 0x229EC (the factory CreateObject 0x621E60 allocates 141804 bytes). Runtime-class record
// 0xEE933C (registered at 0xD6A120, deleter 0x60F2E0), base CNIFMainFrame. Also the base of
// CNIFFortressMapFrame (its members start at 0x229F4).
//
// Primary vtable 0xD99B94 (CNIFMainFrame's layout + slot 51); overrides:
//   0 0x620F40 GetClassMetadataAddress   1 0x620F60 GetClassMetadataValue
//   2 0x622B40 ~CNIFWorldMap             3 0x60F330 GetSharedDispatchMetadata
//   5 0x6191D0 OnTimer                  10 0x60F340 OnCreate
//  12 0x624360 UpdateChildrenAndOrder   13 0x624380 DispatchEnabledPhases (the draw)
//  17 0x623220 DispatchInputTree        23 0x624550 SetVisible
//  38 0x620550 MoveTo                   39 0x621090 MoveToAlias        40 0x6160D0 VirtualHook40
//   new: 51 0x60F4D0 UpdateViewport
// Secondary (CNIFTextBoard, 0xD99B4C): only the destructor thunk (0x620F50).
// Message map 0xD99074 (entries stored by the dynamic initializer 0xD6A130): OnBindControls
// (0x620F70), OnToggleSize (0x61EE80), OnShowWorldOverview (0x6231E0), 0x617ED0, 0x617EB0,
// OnMonsterAreaToggle (0x6255C0), OnDestinationConfirmed (0x60F5F0).
class CNIFWorldMap : public CNIFMainFrame
{
public:
    enum
    {
        WORLD_TILE_COLUMNS   = 33,
        WORLD_TILE_ROWS      = 11,
        DUNGEON_TILE_COUNT   = 32,    // per side
        BORDER_QUAD_COUNT    = 4,
        DUNGEON_MAP_ID_FIRST = 2000,  // map ids above are dungeon maps
    };
    // m_nSizeMode
    enum
    {
        SIZE_LARGE = 0,   // the 640 x 384 view
        SIZE_SMALL = 1,   // the 256 x 256 view
    };
    // Timers.
    enum
    {
        TIMER_REFRESH = 11,   // 60 ms while the map refreshes (SetRefreshTimerEnabled)
    };

    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x620F40): the CNIFWorldMap runtime-class record (0xEE933C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x620F60): the record's +0x0C dword (0xEE9348, its base-class link).
    virtual int GetClassMetadataValue();
    // slot 2: real destructor 0x621ED0 (scalar deleting 0x622B40 frees through MemCacheFree).
    virtual ~CNIFWorldMap();
    // slot 3 (0x60F330): the message map 0xD99074.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x60F340): CNIFMainFrame::OnCreate; 1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x624360): the first update after the local player exists initializes the map.
    virtual void UpdateChildrenAndOrder();
    // slot 38 (0x620550): move the window; the map scrolls with it, the border and the player marker
    // follow.
    virtual void MoveTo(int x, int y);
    // slot 39 (0x621090): MoveTo.
    virtual void MoveToAlias(int x, int y);
    // slot 5 (0x6191D0, not ported yet): the marker animation timers.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 13 (0x624380, not ported yet): the draw of the map, the markers and the overlays.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x623220, not ported yet): hover, click, drag and wheel on the map.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 23 (0x624550, not ported yet): show / hide the map.
    virtual int SetVisible(unsigned char bVisible);
    // slot 40 (0x6160D0, not ported yet): load the textures of the current map (LoadMapTextures).
    virtual void VirtualHook40();
    // --- new virtual slot 51 ---
    // slot 51 (0x60F4D0): the view rectangle inside the window (by the size mode).
    virtual void UpdateViewport();

public:
    // 0x620C80
    CNIFWorldMap();

    // 0x621E60: factory create entry of the runtime-class record: MemCacheAlloc(0x229EC) + ctor; NULL
    // when the allocation fails.
    static CNIFWorldMap* CreateObject();
    // 0x60F2E0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFWorldMap* pObject);

    // --- message-map handlers ---
    // 0x620F70 (not ported yet): the controls, the destination markers, the marker refresh.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x61EE80: toggle the size; the map centres on the player; a window pushed off the left screen
    // edge moves back.
    void OnToggleSize(const int* pInfo, const void* pArgument);
    // 0x6231E0: the world overview centred on the player (the auto move is suspended); the floor
    // selector hides.
    void OnShowWorldOverview(const int* pInfo, const void* pArgument);
    // 0x6255C0 (not ported yet)
    void OnMonsterAreaToggle(const int* pInfo, const void* pArgument);
    // 0x60F5F0: the destination dwDestination was chosen: the pending destination message box (type
    // m_nDestinationBoxType) is answered; the map hides. 0.
    int  OnDestinationConfirmed(DWORD dwDestination, int nArg);

    // --- inline accessors of the original ---
    // 0x60FC00 / 0x60FC10 / 0x60FC20 / 0x60FC30 / 0x60FC40 / 0x60FC50 / 0x60F650
    BYTE  IsAutoMovePending() const           { return m_bAutoMovePending; }
    void  SetAutoMovePending(BYTE bPending)   { m_bAutoMovePending = bPending; }
    BYTE  IsAutoMoveSuspended() const         { return m_bAutoMoveSuspended; }
    void  SetAutoMoveSuspended(BYTE bSuspend) { m_bAutoMoveSuspended = bSuspend; }
    BYTE  IsDestinationMode() const           { return m_bDestinationMode; }
    int   GetSizeMode() const                 { return m_nSizeMode; }
    DWORD GetDestinationSelection() const     { return m_dwDestinationSelection; }

    // --- lifecycle / geometry ---
    // 0x60F350: the four 4 x 4 corner quads of the window edge at the corners of m_rcViewport.
    void UpdateBorderVertices();
    // 0x60F530: pPoint lies in m_rcViewport.
    bool IsPointInViewport(POINT point) const;
    // 0x60F5B0: the refresh timer (60 ms) runs / stops.
    void SetRefreshTimerEnabled(BYTE bEnabled);
    // 0x616B80: the auto move flag; the move controls follow.
    void SetAutoMove(BYTE bAutoMove);
    // 0x621C60: the floor nFloor of the current dungeon map is shown.
    void SelectDungeonFloor(int nUnused, int nFloor);
    // 0x61CA20: the large view (650 x 422) becomes the small one (268 x 296) or back; the buttons
    // move along; the title and the map geometry follow.
    void ToggleMapSize();
    // 0x61CC30: the map scrolls so that the player marker is at the centre of the view.
    void CenterOnPlayer();
    // 0x622B60: the map dwMapId (bLocal 0: the world overview) becomes the current one: its title,
    // picture, world rectangle and scale, overlays and guild marks.
    void SelectMap(int bLocal, DWORD dwMapId);
    // 0x623060 (UpdateChildrenAndOrder, once): the local map count; with the auto move the map at the
    // player's position (a local map, the world overview or a dungeon map) is selected.
    void InitializeCurrentMap();

    // --- members not ported yet (units C_CNIFWorldMap_1 / _2) ---
    void UpdateDungeonPlayerPosition();                         // 0x60F660
    void ClampAndScrollDungeonTiles();                          // 0x60F7D0
    void ProjectDungeonEntrance();                              // 0x60FA90
    void UpdatePlayerMapPosition(int nArg);                     // 0x610980
    DWORD FindMapIdAtPosition(WORD wRegion, D3DXVECTOR3 vPos);  // 0x610D30
    bool IsOnDungeonFloor();                                    // 0x610ED0
    bool ValidateMapDestination(DWORD dwQuestId);               // 0x612E60
    void UpdateMapTitle(int bLocal, DWORD dwMapId);             // 0x612FD0
    void ShowFortressTooltip();                                 // 0x613260
    void UpdateDungeonMapTitle();                               // 0x6145E0
    bool ShouldDrawPlayerMarker();                              // 0x614890
    void ShowOverlayTooltip();                                  // 0x614950
    void UpdateAutoMoveControls();                              // 0x616870
    void RefreshTitle();                                        // 0x616A20
    void SetGuidePanelVisible(BYTE bVisible, int x, int y);     // 0x616BA0
    void ClearMapMarkers();                                     // 0x6189C0
    void ClearMapOverlays();                                    // 0x619070
    void LoadDestinationMarkers();                              // 0x6192F0
    void UpdateDungeonGeometry();                               // 0x6196D0
    void AddCustomMapOverlay();                                 // 0x619AE0
    void ClearCustomMapOverlays();                              // 0x61A620
    void UpdateMapGeometry();                                   // 0x61B510
    void DrawQuestNpcMarkers();                                 // 0x61BAC0
    void DrawHuntingPointMarkers();                             // 0x61BE40
    void DrawMapOverlays();                                     // 0x61C360
    void DrawWindowBorder();                                    // 0x61C4E0
    void ScrollMap(int x, int y);                               // 0x61C5A0
    void DrawFortressMarkers();                                 // 0x61CE40
    void DrawSelectedMarker();                                  // 0x61D700
    void RefreshFortressMap();                                  // 0x61DD30
    void DrawDestinationMarkers();                              // 0x61E270
    void DrawDungeonTiles();                                    // 0x61E5E0
    void DrawCustomMapTiles();                                  // 0x61E700
    void DrawCustomMapOverlays();                               // 0x61E890
    void DrawPlayerAndPartyMarkers();                           // 0x61EEC0
    void DrawMapTiles();                                        // 0x620400
    void RefreshMapMarkers();                                   // 0x6205B0
    void DrawGuildMarks();                                      // 0x620C10
    void LoadMapOverlays(DWORD dwMapId);                        // 0x6210B0
    void SelectDungeonMap(DWORD dwMapId);                       // 0x6217E0
    void ClearGuildMarks();                                     // 0x621DD0
    void LoadGuildMarks();                                      // 0x622750
    void SetDestinationMode(int nMode, int nDestination);       // 0x622DD0
    void CenterOnMapLocation();                                 // 0x622F00
    void OnRegionChanged();                                     // 0x624A50
    void AddMonsterAreaOverlay(CWorldMapGuideData* pGuide, int nArg, DWORD dwColor);   // 0x624F40
    void ShowTargetLocations(DWORD dwQuestId);                  // 0x6256E0
    // 0x612920 (free, not ported yet): the dungeon floor byFloor named strName is not the local
    // player's instance.
    static BYTE CompareDungeonInstance(BYTE byFloor, LWString strName);

    // --- the NIFWorldMap.cpp helpers (free functions of the original) ---
    // 0x60FBD0: the instance info of the region wRegion (NULL without instance infos).
    static CWorldMap_InstanceInfo* FindDungeonRegion(WORD wRegion);
    // 0x614170: the name (Option1 column) of the fortress map whose region rectangle holds wRegion
    // (its id into *pMapId); empty when none.
    static LWString FindMapContainingRegion(WORD wRegion, D3DXVECTOR3 vPos, DWORD* pMapId);
    // 0x614280 (thiscall, this unused): the dungeon map of the region wRegion (the local player's
    // instance of it); 0 when none.
    static DWORD FindDungeonMapForRegion(WORD wRegion);
    // 0x6143B0: the dungeon map of the same dungeon as dwMapId on floor nFloor; 0 when none.
    static DWORD FindDungeonFloorMap(DWORD dwMapId, int nFloor);

public:
    BYTE                        m_bMapInitialized;          // +0x798 InitializeCurrentMap ran (ctor 0)
    BYTE                        m_ab799[3];
    DWORD                       m_adw79C[4];                // +0x79C .. +0x7AB
    DWORD                       m_dwMapId;                  // +0x7AC the current map (1 .. 1000 local, 1001 .. 1999 fortress, > 2000 dungeon; ctor 0)
    BYTE                        m_b7B0;                     // +0x7B0 (ctor 0)
    BYTE                        m_bAutoMovePending;         // +0x7B1 (ctor 0)
    BYTE                        m_b7B2;                     // +0x7B2 (ctor 1)
    BYTE                        m_b7B3;                     // +0x7B3 (ctor 0)
    BYTE                        m_b7B4;                     // +0x7B4 (ctor 0)
    BYTE                        m_b7B5;                     // +0x7B5 (ctor 0)
    BYTE                        m_b7B6;                     // +0x7B6 (ctor 0)
    BYTE                        m_b7B7;
    LString                     m_strMapTexture;            // +0x7B8 the picture of the current local map (SelectMap)
    IDirect3DTexture9*          m_pMapTexture;              // +0x7D4 its cached texture (AcquireCachedTextureByName; ctor NULL)
    DWORD                       m_adw7D8[4];                // +0x7D8 custom map tile info (ctor 0)
    DWORD                       m_adw7E8[6];                // +0x7E8 .. +0x7FF
    IDirect3DTexture9*          m_aapWorldTileTex[WORLD_TILE_COLUMNS][WORLD_TILE_ROWS];     // +0x800
    SMapQuad                    m_aaWorldTileQuads[WORLD_TILE_COLUMNS][WORLD_TILE_ROWS];    // +0xDAC
    SMapQuad                    m_fullMapQuad;              // +0x95CC the single-picture map
    SMapQuad                    m_aBorderQuads[BORDER_QUAD_COUNT];   // +0x962C the window edge corners
    float                       m_fPlayerX;                 // +0x97AC the player's position on the map picture
    float                       m_fPlayerY;                 // +0x97B0
    float                       m_fInstancePlayerX;         // +0x97B4 ... in an instance region (ctor 0)
    float                       m_fInstancePlayerY;         // +0x97B8 (ctor 0)
    DWORD                       m_adw97BC[4];               // +0x97BC .. +0x97CB
    int                         m_nSizeMode;                // +0x97CC SIZE_* (ctor 0)
    int                         m_nMapMode;                 // +0x97D0 0 world, 1 local, 2 dungeon (ctor 0)
    DWORD                       m_dw97D4;                   // +0x97D4 (ctor 0)
    RECT                        m_rcViewport;               // +0x97D8 {x, y, cx, cy} (UpdateViewport)
    int                         m_nMapLeft;                 // +0x97E8 the world X / Z the map picture covers (SelectMap)
    int                         m_nMapTop;                  // +0x97EC
    int                         m_nMapRight;                // +0x97F0
    int                         m_nMapBottom;               // +0x97F4
    float                       m_fScaleX;                  // +0x97F8 world units per picture pixel
    float                       m_fScaleY;                  // +0x97FC
    DWORD                       m_dw9800;                   // +0x9800 (ctor 0)
    DWORD                       m_dw9804;                   // +0x9804 (ctor 0)
    DWORD                       m_dw9808;                   // +0x9808 the selected marker (ctor 0; CNIFFortressMapFrame watches it)
    DWORD                       m_adw980C[2];               // +0x980C
    CNIFWnd*                    m_pWnd9814;                 // +0x9814 placed by ToggleMapSize
    CNIFWnd*                    m_pWnd9818;                 // +0x9818 shown by the map mode (UpdateAutoMoveControls)
    CNIFWnd*                    m_pAutoMoveButton;          // +0x981C wmap_button_automatic / _passivity
    CWorldMap_MapInfo*          m_pMapInfo;                 // +0x9820 the current world / local map (ctor NULL)
    BYTE                        m_b9824;                    // +0x9824 (ctor 0)
    BYTE                        m_ab9825[3];
    LList<SMapOverlay*>::Type   m_listOverlays;             // +0x9828
    LList<SMapMarker*>::Type    m_listMarkers9834;          // +0x9834
    LList<SMapMarker*>::Type    m_listMarkers9840;          // +0x9840
    LList<SMapMarker*>::Type    m_listMarkers984C;          // +0x984C
    LList<SMapMarker*>::Type    m_listMarkers9858;          // +0x9858
    BYTE                        m_abGuildMarkTable[0x120];  // +0x9864 (ctor zeroed)
    CNIFWnd*                    m_pWnd9984;                 // +0x9984 (ctor NULL; the destructor deletes it)
    CIFMessageBox*              m_pDestinationBox;          // +0x9988 (ctor NULL)
    DWORD                       m_dwDestinationSelection;   // +0x998C (OnDestinationConfirmed)
    BYTE                        m_bDestinationMode;         // +0x9990 (ctor 0)
    BYTE                        m_ab9991[3];
    int                         m_nDestinationBoxType;      // +0x9994 (ctor 0)
    BYTE                        m_b9998;                    // +0x9998 (ctor 0)
    BYTE                        m_b9999;                    // +0x9999 (ctor 0)
    BYTE                        m_b999A;                    // +0x999A (ctor 0)
    BYTE                        m_b999B;
    CNIFWnd*                    m_pFloorSelector;           // +0x999C shown for a dungeon of more than one floor (ctor NULL)
    CWorldMap_DungeonMapInfo*   m_pDungeonInfo;             // +0x99A0 the current dungeon map (ctor NULL)
    IDirect3DTexture9*          m_aapDungeonTileTex[DUNGEON_TILE_COUNT][DUNGEON_TILE_COUNT];   // +0x99A4 (ctor zeroed)
    SMapQuad                    m_aaDungeonTileQuads[DUNGEON_TILE_COUNT][DUNGEON_TILE_COUNT];  // +0xA9A4
    CNIFWorldMapGuide*          m_pGuide;                   // +0x229A4 the guide panel
    CNIFWnd*                    m_pWnd229A8;                // +0x229A8 shown in the large size (ctor NULL)
    BYTE                        m_bAutoMoveSuspended;       // +0x229AC (ctor 0)
    BYTE                        m_bCustomMapActive;         // +0x229AD (ctor 0)
    BYTE                        m_ab229AE[2];
    LSet<DWORD>::Type           m_setCustom;                // +0x229B0
    LVector<SCustomMapTile*>::Type m_vecCustomTiles;        // +0x229BC
    LList<DWORD>::Type          m_list229CC;                // +0x229CC
    int                         m_nLocalMapCount;           // +0x229D8 the world map infos without the fortress maps (ctor 0)
    LVector<DWORD>::Type        m_vec229DC;                 // +0x229DC

private:
    CNIFWorldMap(const CNIFWorldMap&);            // not defined
    CNIFWorldMap& operator=(const CNIFWorldMap&); // not defined
};

C_ASSERT(sizeof(CNIFWorldMap) == 0x229EC);
C_ASSERT(offsetof(CNIFWorldMap, m_bMapInitialized)      == 0x798);
C_ASSERT(offsetof(CNIFWorldMap, m_dwMapId)              == 0x7AC);
C_ASSERT(offsetof(CNIFWorldMap, m_bAutoMovePending)     == 0x7B1);
C_ASSERT(offsetof(CNIFWorldMap, m_strMapTexture)        == 0x7B8);
C_ASSERT(offsetof(CNIFWorldMap, m_pMapTexture)          == 0x7D4);
C_ASSERT(offsetof(CNIFWorldMap, m_aapWorldTileTex)      == 0x800);
C_ASSERT(offsetof(CNIFWorldMap, m_aaWorldTileQuads)     == 0xDAC);
C_ASSERT(offsetof(CNIFWorldMap, m_fullMapQuad)          == 0x95CC);
C_ASSERT(offsetof(CNIFWorldMap, m_aBorderQuads)         == 0x962C);
C_ASSERT(offsetof(CNIFWorldMap, m_fPlayerX)             == 0x97AC);
C_ASSERT(offsetof(CNIFWorldMap, m_nMapLeft)             == 0x97E8);
C_ASSERT(offsetof(CNIFWorldMap, m_fScaleY)              == 0x97FC);
C_ASSERT(offsetof(CNIFWorldMap, m_nSizeMode)            == 0x97CC);
C_ASSERT(offsetof(CNIFWorldMap, m_rcViewport)           == 0x97D8);
C_ASSERT(offsetof(CNIFWorldMap, m_dw9800)               == 0x9800);
C_ASSERT(offsetof(CNIFWorldMap, m_pWnd9814)             == 0x9814);
C_ASSERT(offsetof(CNIFWorldMap, m_pMapInfo)             == 0x9820);
C_ASSERT(offsetof(CNIFWorldMap, m_listOverlays)         == 0x9828);
C_ASSERT(offsetof(CNIFWorldMap, m_listMarkers9858)      == 0x9858);
C_ASSERT(offsetof(CNIFWorldMap, m_abGuildMarkTable)     == 0x9864);
C_ASSERT(offsetof(CNIFWorldMap, m_pWnd9984)             == 0x9984);
C_ASSERT(offsetof(CNIFWorldMap, m_dwDestinationSelection) == 0x998C);
C_ASSERT(offsetof(CNIFWorldMap, m_bDestinationMode)     == 0x9990);
C_ASSERT(offsetof(CNIFWorldMap, m_nDestinationBoxType)  == 0x9994);
C_ASSERT(offsetof(CNIFWorldMap, m_pFloorSelector)       == 0x999C);
C_ASSERT(offsetof(CNIFWorldMap, m_pDungeonInfo)         == 0x99A0);
C_ASSERT(offsetof(CNIFWorldMap, m_aapDungeonTileTex)    == 0x99A4);
C_ASSERT(offsetof(CNIFWorldMap, m_aaDungeonTileQuads)   == 0xA9A4);
C_ASSERT(offsetof(CNIFWorldMap, m_pGuide)               == 0x229A4);
C_ASSERT(offsetof(CNIFWorldMap, m_bAutoMoveSuspended)   == 0x229AC);
C_ASSERT(offsetof(CNIFWorldMap, m_setCustom)            == 0x229B0);
C_ASSERT(offsetof(CNIFWorldMap, m_vecCustomTiles)       == 0x229BC);
C_ASSERT(offsetof(CNIFWorldMap, m_list229CC)            == 0x229CC);
C_ASSERT(offsetof(CNIFWorldMap, m_vec229DC)             == 0x229DC);

// 0x00EE933C: the CNIFWorldMap runtime-class record (defined in CNIFWorldMap.cpp).
extern SGWndRuntimeClass g_CNIFWorldMapRuntimeClass;
