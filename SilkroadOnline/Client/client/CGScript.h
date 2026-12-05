#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include <d3dx9math.h>            // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LHashMap / LList / LMap / LSet / LVector / LString / LWString
#include "CGWnd.h"
#include "CScriptCommandBase.h"
#include "SScriptCameraShake.h"
#include "SScriptLetterbox.h"
#include "SScriptLoopVar.h"

class CStringLineReaderW;
class IFileManager;
class CIEntity;
class CIObject;
class CICharactor;
class CIFWnd;
class CCameraScenario;
struct sIFStaticFade;
struct SGWndRuntimeClass;

// CGScript (RTTI .?AVCGScript@@, source D:\vss-od\Silkroad\Client\client\GScript.cpp): the client script
// VM - a window that parses a cut-scene script (lines `<seconds> <token> args...`) into SC_* commands
// (CScriptCommandBase), runs them by script time every frame, and owns the scene state the commands
// build: script objects and effects, text boxes, fades, the script camera (with its shake) and the
// cinema bars. Base CGWnd at +0 (primary vftable 0xD8590C, 38 slots). sizeof 0x2E0: the factory 0x52CFC0
// allocates 736 bytes. Every instance is kept in s_setInstances; the token table s_hashScriptFunctions
// is filled once (RegisterScriptFunctions) by the first constructor.
//
// Overridden slots: 0, 1, 2 (deleting 0x529560), 3 (message map 0xD82F84), 5 OnTimer 0x506DB0,
// 10 OnCreate 0x503CD0, 11 OnDestroy 0x503D00, 12 Update 0x51D6B0, 13 Render 0x520560,
// 17 DispatchInputTree 0x503E30; the rest are CGWnd's.
class CGScript : public CGWnd
{
public:
    // --- slot overrides ---
    virtual void* GetClassMetadataAddress();           // slot 0  (0x5290B0)
    virtual int GetClassMetadataValue();               // slot 1  (0x5290C0)
    virtual ~CGScript();                               // slot 2  (0x528D10; deleting 0x529560)
    virtual void* GetSharedDispatchMetadata();         // slot 3  (0x503CC0)
    // slot 5 (0x506DB0): timer 1 ends the camera timers 1 and 2 and the shake; timer 2 advances the
    // running shake.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x503CD0): remember the screen size of the display mode. 1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x503D00): 1.
    virtual char OnDestroy();
    // slot 12 (0x51D6B0, Update): advance the script time and run the due commands, advance the static
    // fades (a finished one is deleted) and the cinema bars; while the script camera is on, aim it
    // (camera track, following the target, plus the shake) and hand it to the game camera.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x520560, Render): the lighting, the bars' frame and the bars.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x503E30): no input. 0.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x52C960
    CGScript();

    // 0x52CFC0 / 0x503AB0 (the runtime-class factory and deleter)
    static CGScript* CreateObject();
    static void DestroyObject(CGScript* pObject);

    // 0x51CD10: drop everything the script created: the script objects (bImmediate: at once, else
    // faded), the queued commands, the stop effects, the animations (their primitives released), the
    // hidden-objects mode, the text boxes, the static fades, the effects and the deferred commands.
    void  ClearAll(int bImmediate);
    // 0x5162A0: show the local player and the script's player objects again and leave the cinema mode.
    void  RestoreGameState();
    // 0x518770: run the queued commands due before dwNowMs (only when time advanced from dwPrevMs); a
    // command is deleted after it ran. -1 from a command stops the script, 2 ends this run.
    void  ExecuteCommands(DWORD dwPrevMs, DWORD dwNowMs);
    // 0x503D30: aim the script camera at m_pCameraTarget, lifted by the local player's height for the
    // game camera's zoom (whose distance it takes).
    void  UpdateCameraTarget();
    // 0x506BC0: move the script camera along the camera scenario m_pCameraTrack.
    void  UpdateCameraPath();
    // 0x506AD0: drop the camera scenario and give the game camera back: its distance kept
    // (FLAG_END_KEEP_CAMERA, S_End) or the camera saved when the script camera took over restored.
    void  EndCinematicMode();
    // 0x503D10 (inline): bit FLAG_CAMERA_TRACK of m_dwFlags.
    void  SetCameraTrackEnabled(BOOL bEnabled)
    {
        if ( bEnabled )
            m_dwFlags |= FLAG_CAMERA_TRACK;
        else
            m_dwFlags &= ~FLAG_CAMERA_TRACK;
    }
    // (inline in 0x506F40 / 0x507000) the script camera takes over the game camera; the game camera
    // and the world's region are kept for EndCinematicMode.
    void  BeginScriptCamera();

    // m_dwFlags
    enum
    {
        FLAG_CAMERA_TRACK    = 0x01,   // the camera follows m_pCameraTrack
        FLAG_END_KEEP_CAMERA = 0x02,   // S_End: the game camera stays where the script left it
    };
    // 0x503C70 (cdecl; the script argument is unused): bActive 1 hides the interface windows (unless the
    // status bars are already hidden) and locks the input; 0 shows them and unlocks it.
    void  SetUiModeActive(int bActive);
    // 0x5161F0 (stdcall): show (bVisible 1) or hide the local player's COS objects.
    void  SetPlayerObjectsVisible(BYTE bVisible);

    // 0x503E50: the 800 x 600 script coordinates (x, y) on the screen size of OnCreate.
    void  ScaleScreenCoordinates(int x, int y, int* px, int* py);
    // 0x503EB0: a position on the remembered screen size moved to a nWidth x nHeight screen.
    void  ScaleToScreen(int nWidth, int nHeight, int x, int y, int* px, int* py);
    // The anchors of the *Ex window commands (horizontal: left / centre / right, vertical: top /
    // centre / bottom).
    enum { ANCHOR_NEAR = 0, ANCHOR_CENTER = 1, ANCHOR_FAR = 2 };
    // 0x503F10: the top-left corner of a nWidth x nHeight window whose self anchor sits on the screen
    // anchor, moved by (nOffsetX, nOffsetY). Returns pPoint.
    POINT* CalcAnchoredPosition(POINT* pPoint, BYTE byScreenAnchorX, BYTE byScreenAnchorY, BYTE bySelfAnchorX,
                                BYTE bySelfAnchorY, UINT nWidth, UINT nHeight, int nOffsetX, int nOffsetY);

    // --- the script text (GScript.cpp) ---
    // 0x52D200: run the script file strPath (from pFileManager's pack, else from the disk); "|EUROP_INTRO"
    // and "|CHINA_JANGAN" build the intro scenes instead. The script time restarts at 0.
    BOOL  ExecuteScriptFile(const LString& strPath, IFileManager* pFileManager);
    // 0x52D030: load, strip the comments of and parse the script file; the object names are forgotten
    // afterwards.
    BOOL  LoadScript(const LString& strPath, IFileManager* pFileManager);
    // 0x52CDB0: parse every line of the script text (changed in place: the lines are cut there), then
    // queue the parsed commands by time. FALSE at the first line that does not parse.
    BOOL  ParseScript(wchar_t* pszText, int nLength);
    // 0x52CD00: an "SS_LOOP" header starts a loop block (ParseLoopBlock); any other line is a command.
    BOOL  ParseStatement(CStringLineReaderW* pReader, CStringProcessW* pLine);
    // 0x52CC00: after one or more "SS_LOOP" headers, the "{" ... "}" body: every line is parsed once per
    // combination of the loop variables (ExpandLoop).
    BOOL  ParseLoopBlock(CStringLineReaderW* pReader, LVector<SScriptLoopVar>::Type* pVars);
    // 0x520E70: run the loop variable *pnDepth - 1 over its range; the innermost one parses the body.
    BOOL  ExpandLoop(LVector<SScriptLoopVar>::Type* pVars, int* pnDepth, LVector<LWString>::Type* pBody);
    // 0x5205E0: parse the body lines with the loop variables' current values written in.
    BOOL  ExpandLoopBody(LVector<SScriptLoopVar>::Type* pVars, int* pnDepth, LVector<LWString>::Type* pBody);
    // 0x51E4C0: parse one command line `<seconds> <token> args...` into m_lstParsed: the token's parse
    // handler builds the command, its "Process_<token>" handler runs it.
    BOOL  ParseCommand(CStringProcessW* pLine);
    // 0x513810: the rest of pLine with "#rand(<min>,<max>)" replaced by a random value and
    // "#party(<n>)" by the name of party member n. FALSE when "#party(" is used outside a party.
    BOOL  ExpandExpressions(CStringProcessW* pLine, LWString* pstrOut);
    // 0x510F40: a text argument: the quotes removed, "*<key>" replaced by the key's text, and every
    // "%s" / "%d" by the argument after the first comma.
    void  ExpandText(LWString& strText);
    // 0x50E9A0 (cdecl, varargs): "===> <text>" into the script log text box (when there is one).
    void  DebugLog(const wchar_t* pszFormat, ...);

    // 0x520260: the id of the object name strName (a new one when it is unknown).
    DWORD RegisterObjectName(const LWString& strName);
    // 0x520370: the id of the object name strName (registered when it is unknown).
    DWORD ResolveObjectName(const LWString& strName);
    // 0x520580: entering the area strArea ("EUROP_CONSTANTINOPLE": the Europe intro objects). 1.
    int   HandleRegionTransition(const LString& strArea);

    // 0x51AA50: the script character dwObjectId; NULL (logged) when there is none.
    CICharactor* GetScriptObject(DWORD dwObjectId);
    // 0x51AAC0: the window dwId; NULL (logged) when there is none.
    CIFWnd* GetIFWnd(DWORD dwId);
    // 0x51AB30: forget the window dwId (logged when there is none).
    void  ReleaseIFWnd(DWORD dwId);
    // 0x51A900 (OnChangedScreenSize): move the script text boxes to the new screen size nWidth x
    // nHeight and remember it. 0.
    int   RepositionWindows(int nWidth, int nHeight);
    // 0x51ABA0: remove the script character dwObjectId from the world and the script. FALSE (logged)
    // when there is none.
    BOOL  ScriptObjectRelease(DWORD dwObjectId);
    // 0x51D3E0: the animation primitive of the loaded animation file strName; NULL when not loaded.
    void* GetPrimAni(const LWString& strName);
    // 0x51D4D0: the animation handle of the loaded animation file strName; NULL when not loaded.
    void* FindAnimationHandle(const LWString& strName);
    // 0x51D5C0: remember pHandle as the animation handle of the loaded animation file strName.
    void  SetAnimationHandle(const LWString& strName, void* pHandle);
    // 0x5203E0: load the animation file strName once (through the resource manager); its primitive.
    void* LoadAnimation(const LWString& strName);

    // --- the parse handlers (the function table's "<token>" entries) ---
    // S_CameraRelease (0x504370) and S_CameraStart (0x5043A0) take no arguments: a plain CScriptCommandBase.
    void  Parse_S_CameraRelease(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);       // 0x504370
    void  Parse_S_CameraStart(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);         // 0x5043A0
    void  Parse_S_SetWorldTime(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);        // 0x50A750
    void  Parse_S_CameraCreate(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);        // 0x50AD90
    void  Parse_S_CameraInsert(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);        // 0x50AEA0
    void  Parse_S_CameraTeleport(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);      // 0x50B1A0
    void  Parse_S_CameraShake(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);         // 0x50B460
    void  Parse_S_CameraSetState(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);      // 0x50B600
    void  Parse_S_ViewSightRanger(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);     // 0x50B710
    void  Parse_S_SubTitle(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);            // 0x50B880
    void  Parse_S_SoundPlay(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);           // 0x511BF0
    void  Parse_S_SetBGM(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);              // 0x511E20
    void  Parse_S_ObjectRelease(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);       // 0x522280
    void  Parse_S_ObjectMoveTo(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);        // 0x522370
    void  Parse_S_ObjectTurn(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);          // 0x5225A0
    void  Parse_S_ObjectMotionState(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);   // 0x522720
    void  Parse_S_ObjectOptionSet(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);     // 0x521520
    void  Parse_S_ObjectEquipSet(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);      // 0x526E50
    void  Parse_S_ObjectAniToName(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);     // 0x526FD0
    void  Parse_S_ObjectAniToNameDel(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);  // 0x5272A0
    void  Parse_S_ObjectAniToIndex(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);    // 0x5274D0
    void  Parse_S_ObjectAniToIndexDel(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators); // 0x527730
    void  Parse_S_ObjectAniStopAll(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);    // 0x527900
    void  Parse_S_StaticCreate(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);        // 0x5232E0
    void  Parse_S_StaticCreateEx(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);      // 0x523700
    void  Parse_S_StaticRelease(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);       // 0x523F40
    void  Parse_S_TextBoxCreate(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);       // 0x524030
    void  Parse_S_TextBoxCreateEx(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);     // 0x524330
    void  Parse_S_TextBoxAdd(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);          // 0x524AF0
    void  Parse_S_TextBoxRelease(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);      // 0x524DD0
    void  Parse_S_TextBoxDel(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);          // 0x524EC0
    void  Parse_S_TextBoxDelAll(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);       // 0x524FF0
    void  Parse_S_TextBoxAniCreate(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);    // 0x5250E0
    void  Parse_S_TextBoxAniCreateEx(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);  // 0x5253E0
    void  Parse_S_TextBoxAniRelease(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);   // 0x525BA0
    void  Parse_S_TextBoxAniAdd(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);       // 0x525C90
    void  Parse_S_TextBoxAniDelAll(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);    // 0x526060

    // --- the execute handlers (the function table's "Process_<token>" entries; see PFN_SCRIPT_PROCESS) ---
    int   Process_S_SetWorldTime(CScriptCommandBase* pCommand);          // 0x5041B0
    int   Process_S_CameraRelease(CScriptCommandBase* pCommand);         // 0x504400
    int   Process_S_CameraInsert(CScriptCommandBase* pCommand);          // 0x504440
    int   Process_S_CameraSetState(CScriptCommandBase* pCommand);        // 0x504480
    int   Process_S_ViewSightRanger(CScriptCommandBase* pCommand);       // 0x5044A0
    int   Process_S_CameraStart(CScriptCommandBase* pCommand);           // 0x506F40
    int   Process_S_CameraTeleport(CScriptCommandBase* pCommand);        // 0x507000
    int   Process_S_CameraShake(CScriptCommandBase* pCommand);           // 0x5070F0
    int   Process_S_SubTitle(CScriptCommandBase* pCommand);              // 0x507190
    int   Process_S_SoundPlay(CScriptCommandBase* pCommand);             // 0x5098C0
    int   Process_S_SetBGM(CScriptCommandBase* pCommand);                // 0x509950
    int   Process_S_CameraCreate(CScriptCommandBase* pCommand);          // 0x50EB10
    int   Process_S_ObjectOptionSet(CScriptCommandBase* pCommand);       // 0x51AE40
    int   Process_S_ObjectEquipSet(CScriptCommandBase* pCommand);        // 0x51B000
    int   Process_S_ObjectRelease(CScriptCommandBase* pCommand);         // 0x51B0A0
    int   Process_S_ObjectMoveTo(CScriptCommandBase* pCommand);          // 0x51B0E0
    int   Process_S_ObjectAniToNameDel(CScriptCommandBase* pCommand);    // 0x51B140
    int   Process_S_ObjectAniToIndex(CScriptCommandBase* pCommand);      // 0x51B1F0
    int   Process_S_ObjectAniToIndexDel(CScriptCommandBase* pCommand);   // 0x51B280
    int   Process_S_ObjectAniStopAll(CScriptCommandBase* pCommand);      // 0x51B2E0
    int   Process_S_ObjectTurn(CScriptCommandBase* pCommand);            // 0x51B330
    int   Process_S_ObjectMotionState(CScriptCommandBase* pCommand);     // 0x51B410
    int   Process_S_StaticCreate(CScriptCommandBase* pCommand);          // 0x51B5D0
    int   Process_S_StaticCreateEx(CScriptCommandBase* pCommand);        // 0x51B6C0
    int   Process_S_StaticRelease(CScriptCommandBase* pCommand);         // 0x51B810
    int   Process_S_TextBoxCreate(CScriptCommandBase* pCommand);         // 0x51B880
    int   Process_S_TextBoxCreateEx(CScriptCommandBase* pCommand);       // 0x51B960
    int   Process_S_TextBoxAdd(CScriptCommandBase* pCommand);            // 0x51BA60
    int   Process_S_TextBoxRelease(CScriptCommandBase* pCommand);        // 0x51BB40
    int   Process_S_TextBoxDel(CScriptCommandBase* pCommand);            // 0x51BBB0
    int   Process_S_TextBoxDelAll(CScriptCommandBase* pCommand);         // 0x51BCA0
    int   Process_S_TextBoxAniCreate(CScriptCommandBase* pCommand);      // 0x51BD00
    int   Process_S_TextBoxAniCreateEx(CScriptCommandBase* pCommand);    // 0x51BDE0
    int   Process_S_TextBoxAniRelease(CScriptCommandBase* pCommand);     // 0x51BEE0
    int   Process_S_TextBoxAniAdd(CScriptCommandBase* pCommand);         // 0x51BF50
    int   Process_S_TextBoxAniDelAll(CScriptCommandBase* pCommand);      // 0x51C190
    int   Process_S_ObjectAniToName(CScriptCommandBase* pCommand);       // 0x51EEA0

    // 0x51CBE0 (cdecl): the function table's entry for strName (both handlers NULL when it is missing).
    static UScriptFunction FindScriptFunction(const LWString& strName);
    // 0x507E40 (stdcall): the UTF-16 file strPath from pFileManager into a new buffer *ppszText of
    // *pnChars characters (its byte-order mark replaced by the terminator at the end).
    static BOOL LoadPackFile(wchar_t** ppszText, DWORD* pnChars, const LString& strPath,
                             IFileManager* pFileManager);
    // 0x52C730 (stdcall): the loop variable of the header `SS_LOOP <from> <to> <step> <name>` into *pVars.
    static void ParseLoopHeader(CStringProcessW* pLine, LVector<SScriptLoopVar>::Type* pVars);
    // 0x528690 (stdcall): the body lines up to the "}" line into *pBody.
    static void ReadLoopBody(CStringLineReaderW* pReader, LVector<LWString>::Type* pBody);

    // --- not ported yet (bodies in the CGScript units; see the queue release notes) ---
    void  RenderLighting();                     // 0x51EA20
    void  RenderLetterbox();                    // 0x51D890
    void  SpawnChinaJanganObjects();            // 0x51DBA0
    void  SpawnEuropeIntroObjects();            // 0x51DEA0

public:
    // A loaded animation file of the script (S_ObjectAniToName): the animation handle of its last play
    // (ICompoundObj::SetGeometryAnimation) and the animation primitive (released through the resource
    // manager by ClearAll).
    struct SAnimation
    {
        void* pHandle;
        void* pPrimitive;
    };

    DWORD  m_dwFlags;                               // +0x084 FLAG_*
    BYTE   m_bGameStateSaved;                       // +0x088 SaveGameData ran (the destructor restores)
    BYTE   abyPad089[3];
    LHashMap<LString, SAnimation>::Type m_hashAnimations;    // +0x08C the animation files by name
    LList<DWORD>::Type m_lstScriptObjKeys;          // +0x0B4 the script objects (CICScriptObjManager keys)
    DWORD  m_dwNextObjectId;                        // +0x0C0 the id RegisterObjectName hands out next
    LHashMap<LWString, DWORD>::Type m_hashObjectNames;       // +0x0C4 the object names -> ids
    LMap<DWORD, CICharactor*>::Type m_mapObject;    // +0x0EC the script characters by id (removed
                                                    //        through the entity manager)
    LMap<DWORD, DWORD>::Type m_map0F8;              // +0x0F8 (only emptied by the destructor)
    LMap<DWORD, DWORD>::Type m_mapScriptObjects;    // +0x104 the script objects by id (manager keys)
    LMap<DWORD, CScriptCommandBase*>::Type m_mapDeferredCommands;   // +0x110 owned commands kept by id
    LMap<DWORD, CIFWnd*>::Type m_mapIFWnd;          // +0x11C the windows by id (child windows)
    LMap<DWORD, DWORD>::Type m_mapStopEffects;      // +0x128 the stop effects by id (entity ids, -1:
                                                    //        none; finished by ClearAll)
    DWORD  m_dwScriptTimeMs;                        // +0x134 the script time
    LList<CScriptCommandBase*>::Type m_lstParsed;   // +0x138 the commands in script order (ParseCommand)
    LList<CScriptCommandBase*>::Type m_lstQueue;    // +0x144 the commands to run, by time
    CCameraScenario* m_pCameraTrack;                // +0x150 the camera scenario (S_CameraCreate; UpdateCameraPath)
    int    m_nSavedViewRange;                       // +0x154 the world's view range (SWorld option 8)
                                                    //        before S_ViewSightRanger (-1: unchanged)
    BYTE   m_bCustomCamera;                         // +0x158 the camera does not follow m_pCameraTarget
    BYTE   abyPad159[3];
    DWORD  m_bCameraActive;                         // +0x15C 1: the script camera drives the game camera
    D3DXVECTOR3 m_vSavedLookAt;                     // +0x160 the game camera when the script camera took
    float  m_fSavedPitch;                           // +0x16C over (BeginScriptCamera; EndCinematicMode
    float  m_fSavedYaw;                             // +0x170 restores it)
    float  m_fSavedRoll;                            // +0x174
    float  m_fSavedDistance;                        // +0x178
    WORD   m_wSavedRegionId;                        // +0x17C the world's current region then
    WORD   wPad17E;
    D3DXVECTOR3 m_vCameraLookAt;                    // +0x180 the script camera: look-at point,
    float  m_fCameraPitch;                          // +0x18C pitch,
    float  m_fCameraYaw;                            // +0x190 yaw,
    float  m_fCameraRoll;                           // +0x194 roll
    float  m_fCameraDistance;                       // +0x198 and distance
    SScriptCameraShake m_cameraShake;               // +0x19C
    BYTE   m_by1B8;                                 // +0x1B8
    BYTE   abyPad1B9[3];
    DWORD  m_dw1BC;                                 // +0x1BC
    DWORD  m_dw1C0;                                 // +0x1C0
    SScriptLetterbox m_letterbox;                   // +0x1C4 the cinema bars
    int    m_nScreenWidth;                          // +0x2B8 the display mode's size (OnCreate)
    int    m_nScreenHeight;                         // +0x2BC
    LList<DWORD>::Type m_lst2C0;                    // +0x2C0
    LList<sIFStaticFade*>::Type m_lstStaticFades;   // +0x2CC the running static fades (owned)
    DWORD  m_bObjectsHidden;                        // +0x2D8 the world objects are hidden (ClearAll
                                                    //        shows them again)
    CIObject* m_pCameraTarget;                      // +0x2DC the object the camera follows

    // 0x00EE7648: every live script (the constructor inserts, the destructor erases).
    static LSet<CGScript*>::Type s_setInstances;
    // 0x00EE7654 (g_GScriptFunction): the script tokens -> their parse handlers and "Process_<token>"
    // -> their execute handlers (RegisterScriptFunctions 0x529580).
    static LHashMap<LWString, UScriptFunction>::Type s_hashScriptFunctions;
    // 0x00EE7644: script errors are also written to the chat window.
    static int s_bEchoErrorsToChat;

private:
    CGScript(const CGScript&);              // not defined
    CGScript& operator=(const CGScript&);   // not defined
};

C_ASSERT(offsetof(CGScript, m_dwFlags)             == 0x084);
C_ASSERT(offsetof(CGScript, m_bGameStateSaved)     == 0x088);
C_ASSERT(offsetof(CGScript, m_hashAnimations)      == 0x08C);
C_ASSERT(offsetof(CGScript, m_lstScriptObjKeys)    == 0x0B4);
C_ASSERT(offsetof(CGScript, m_dwNextObjectId)      == 0x0C0);
C_ASSERT(offsetof(CGScript, m_hashObjectNames)     == 0x0C4);
C_ASSERT(offsetof(CGScript, m_mapObject)           == 0x0EC);
C_ASSERT(offsetof(CGScript, m_map0F8)              == 0x0F8);
C_ASSERT(offsetof(CGScript, m_mapScriptObjects)    == 0x104);
C_ASSERT(offsetof(CGScript, m_mapDeferredCommands) == 0x110);
C_ASSERT(offsetof(CGScript, m_mapIFWnd)            == 0x11C);
C_ASSERT(offsetof(CGScript, m_mapStopEffects)      == 0x128);
C_ASSERT(offsetof(CGScript, m_dwScriptTimeMs)      == 0x134);
C_ASSERT(offsetof(CGScript, m_lstParsed)           == 0x138);
C_ASSERT(offsetof(CGScript, m_lstQueue)            == 0x144);
C_ASSERT(offsetof(CGScript, m_pCameraTrack)        == 0x150);
C_ASSERT(offsetof(CGScript, m_nSavedViewRange)     == 0x154);
C_ASSERT(offsetof(CGScript, m_bCustomCamera)       == 0x158);
C_ASSERT(offsetof(CGScript, m_bCameraActive)       == 0x15C);
C_ASSERT(offsetof(CGScript, m_vSavedLookAt)        == 0x160);
C_ASSERT(offsetof(CGScript, m_fSavedPitch)         == 0x16C);
C_ASSERT(offsetof(CGScript, m_fSavedDistance)      == 0x178);
C_ASSERT(offsetof(CGScript, m_wSavedRegionId)      == 0x17C);
C_ASSERT(offsetof(CGScript, m_vCameraLookAt)       == 0x180);
C_ASSERT(offsetof(CGScript, m_fCameraPitch)        == 0x18C);
C_ASSERT(offsetof(CGScript, m_fCameraDistance)     == 0x198);
C_ASSERT(offsetof(CGScript, m_cameraShake)         == 0x19C);
C_ASSERT(offsetof(CGScript, m_by1B8)               == 0x1B8);
C_ASSERT(offsetof(CGScript, m_letterbox)           == 0x1C4);
C_ASSERT(offsetof(CGScript, m_nScreenWidth)        == 0x2B8);
C_ASSERT(offsetof(CGScript, m_lst2C0)              == 0x2C0);
C_ASSERT(offsetof(CGScript, m_lstStaticFades)      == 0x2CC);
C_ASSERT(offsetof(CGScript, m_bObjectsHidden)      == 0x2D8);
C_ASSERT(offsetof(CGScript, m_pCameraTarget)       == 0x2DC);
C_ASSERT(sizeof(CGScript) == 0x2E0);

// 0x00EE767C: "CGScript", sizeof 0x2E0, base CGWnd.
extern SGWndRuntimeClass g_CGScriptRuntimeClass;
