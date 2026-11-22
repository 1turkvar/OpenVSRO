#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjMover.h"

class CByteStream;
class CMsg;

// GObjMobile.cpp: CGObjMobile, the base of the objects that move (CGObjChar and its classes),
// and the readers / writers of its move. GObjPC_PrepareWorldEntry (GameWorldExtern.h) is
// GetMoveAngle and is defined here too.

// ---------------------------------------------------------------------------------------------
// CGObjMobile (vftable 0xAE828C, 306 slots; CBase at +4 with vftable 0xAE8758): runtime class
// 0xADEBA4 ("CGObjMobile", size 0x178, no factory, base CGObj). Slots 213, 223, 224 and 294 stay
// pure. The movers are created by the constructor: by command at +0x14C, by destination at
// +0x150.

class CGObjMobile : public CGObj
{
    BS_DECLARE_RUNTIME_CLASS(CGObjMobile)               // CBase slot 0 (0x48B270)

public:
    // CGObjMobile::ctor (0x48B280, __stdcall)
    CGObjMobile();
    // sub_48B3C0 (CBase slot 1, the deleting destructor 0x48B3A0 / thunk 0x48BF30): the movers
    // are deleted.
    virtual ~CGObjMobile();

    // sub_48B450 (slot 0): CGObj::Reset, then the move (type 0, run) and the speeds.
    virtual void Reset();                                   // 0
    // CGObjMobile::vf124 (0x48B9D0): state 2 stops the move.
    virtual BYTE SetLifeState(BYTE byState, BYTE byArg2, float fTime); // 124
    // CGObjMobile::vf211 (0x48B8C0): CGObj::Update, then the step of the active mover.
    virtual void Update(float fElapsed);                    // 211
    // CGObjMobile::vf212 (0x48B4A0)
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212
    // CGObjMobile::vf214 (0x48B490)
    virtual void Release();                                 // 214
    // CGObjMobile::vf215 (0x48B4D0): the speeds of the reference object, a random direction,
    // run.
    virtual void PostInitialize();                          // 215
    // CGObjMobile::vf230 (0x48BA10): the direction, and the angle of a move by command.
    virtual void SetDirection(float fAngle);                // 230
    // CGObjMobile::vf231 (0x48B660): CGObj::MoveToPlace; a moving object stops (unless 2).
    virtual int MoveToPlace(GOBJ_PLACE place, BYTE byReason); // 231
    // CGObjMobile::vf291 (0x48B5D0): a byte from the message; 3 reads the move (with the speed
    // mode) and refreshes its mover.
    virtual BYTE ReadMoveState(CMsg* pMsg);                 // 291
    // CGObjMobile::vf292 (0x48B570): 2 / 3 write the position (+0xB4), then the byte; 3 the
    // move with the speed mode.
    virtual void WriteMoveState(CMsg* pMsg, BYTE byValue);  // 292
    // CGObjMobile::vf293 (0x48B630): CGObj::vf293, then the move.
    virtual void WriteStateToStream(CByteStream* pStream, int nMode); // 293

    // CGObjMobile::vf300 (0x48B730): both movers stop (by destination first) facing the angle;
    // the second argument is not used.
    virtual void StopMove(float fAngle, int nArg2);         // 300
    // CGObjMobile::vf301 (0x48B6E0): a new move for the mover of its type; 0 when the object is
    // not alive (slot 62 not 1).
    virtual BOOL StartMove(const GOBJ_MOVE_INFO* pInfo);    // 301
    // CGObjMobile::vf302 (0x48B770): the active mover stops turning.
    virtual void StopTurn(float fAngle);                    // 302
    // CGObjMobile::vf303 (0x48B7C0): the speed mode of the move and the current speed.
    virtual void SetSpeedMode(BYTE byMode);                 // 303
    // CGObjMobile::vf304 (0x48B880): the active mover moves.
    virtual BOOL IsMoving();                                // 304
    // CGObjMobile::vf305 (0x48B920): MoveToPlace (reason 0) to the position plus the step.
    virtual int MoveBy(const float* pStep);                 // 305

    // sub_48B840 (object in esi): the angle of the active mover (asserted).
    float GetMoveAngle();
    // sub_48B810 (object in eax, mode in cl; CGObjChar::vf314): the current speed is the walk
    // (0) or the run (1) speed; another mode asserts.
    void SetCurrentSpeed(BYTE byMode);

public:
    CGObjMover*         m_apMover[2];       // +14C by command, by destination
    GOBJ_MOVE_INFO      m_Move;             // +154 the type picks the mover
    float               m_fWalkSpeed;       // +16C Speed1 of the reference object
    float               m_fRunSpeed;        // +170 Speed2 of the reference object
    float               m_fSpeed;           // +174 the current speed
};

C_ASSERT(FIELD_OFFSET(CGObjMobile, m_apMover) == 0x14C);
C_ASSERT(FIELD_OFFSET(CGObjMobile, m_Move) == 0x154);
C_ASSERT(FIELD_OFFSET(CGObjMobile, m_fWalkSpeed) == 0x16C);
C_ASSERT(FIELD_OFFSET(CGObjMobile, m_fSpeed) == 0x174);
C_ASSERT(sizeof(CGObjMobile) == 0x178);

// ---------------------------------------------------------------------------------------------
// The move in messages and streams

// sub_48BAD0 (move in eax, message in edi, flag pushed; slot 292, CGObjChar::vf377 and the
// skill / COS parts): type, the speed mode when bSpeedMode, then for type 0 the flags and the
// angle (0 .. 360 degrees as 0 .. 65535), else the region and the destination (DWORDs in a
// dungeon region, else WORDs).
void MoveInfo_Write(const GOBJ_MOVE_INFO* pInfo, CMsg* pMsg, BOOL bSpeedMode);
// sub_48BC20 (move in edi, message in esi, flag pushed; slot 291, CGObjChar::vf377, sub_4D2200):
// the mirror of MoveInfo_Write (the WORD coordinates sign extended).
void MoveInfo_Read(GOBJ_MOVE_INFO* pInfo, CMsg* pMsg, BOOL bSpeedMode);
// sub_48BE00 (stream in eax, move in edi; slot 293): type, speed mode, then as MoveInfo_Write.
void MoveInfo_WriteToStream(CByteStream* pStream, const GOBJ_MOVE_INFO* pInfo);
