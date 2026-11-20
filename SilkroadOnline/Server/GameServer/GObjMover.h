#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjMobile;

// GObjMover.cpp: the movement of a mobile object (CGObjMobile +0x154) and the two movers that
// drive it: by command (direction and turning, CGObjMoverByCmd) and by destination
// (CGObjMoverByDest). CGObjMobile owns one of each (+0x14C); the move type picks the active one.

// The move of a mobile object (CGObjMobile +0x154, 0x18 bytes). Messages carry it as: type, the
// speed mode (when asked for), then for type 0 the flags and the angle, else the destination.
enum
{
    GOBJ_MOVE_BY_CMD    = 0,    // a direction, the flags say moving / turning
    GOBJ_MOVE_BY_DEST   = 1,    // a destination in a region
    GOBJ_MOVE_NONE      = 0xFF  // asserted where a mover is needed
};

struct GOBJ_MOVE_INFO
{
    BYTE    byType;         // +00 GOBJ_MOVE_*
    BYTE    bySpeedMode;    // +01 0 walk, 1 run (CGObjMobile slot 303)
    WORD    wRegionID;      // +02 the region of the destination (bit 15: dungeon)
    int     x;              // +04 the destination (whole units)
    int     y;              // +08
    int     z;              // +0C
    float   fAngle;         // +10 type 0: the direction in radians
    BYTE    byFlags;        // +14 type 0: bit 0 moving, 0x10 / 0x20 turning left / right
    BYTE    m_pad15[3];     // +15
};

C_ASSERT(sizeof(GOBJ_MOVE_INFO) == 0x18);

// sub_48C930 (out in edi, position in esi; sub_58E5F0): the position as whole units (truncated).
void Vec3_ToInt(int* pOut, const float* pPos);

// ---------------------------------------------------------------------------------------------
// CGObjMover (vftable 0xAE87C4, 0x10 bytes): the base of the movers. Slots 3 .. 10 are pure.

class CGObjMover
{
public:
    // sub_48BF70 (mover in eax): no owner, no move, not moving.
    CGObjMover()
    {
        m_pOwner = NULL;
        m_pMove = NULL;
        m_bMoving = 0;
    }
    // 0x48BFB0 (scalar deleting 0x48BF90)
    virtual ~CGObjMover() {}                                                // 0

    // CGObjMover::vf01 (0x48BFC0): the owner and its move (+0x154); TRUE.
    virtual BOOL SetOwner(CGObjMobile* pOwner);                             // 1
    // CGObjMover::vf02 (0x48BF60): the speed mode of the move is written back to the move.
    virtual void Refresh();                                                 // 2
    // The step of fElapsed seconds into pStep; TRUE while moving.
    virtual BOOL GetStep(float fElapsed, float* pStep) = 0;                 // 3
    // A new move from a message; TRUE when it was taken.
    virtual BOOL Start(const GOBJ_MOVE_INFO* pInfo) = 0;                    // 4
    virtual void StopTurn(float fAngle) = 0;                                // 5
    virtual void Stop(float fAngle) = 0;                                    // 6
    virtual float GetAngle() = 0;                                           // 7
    virtual BOOL IsTurning() = 0;                                           // 8
    virtual BOOL HasArrived() = 0;                                          // 9
    virtual void Turn(float fElapsed) = 0;                                  // 10

    // sub_48BFE0 (mover in eax, mode in dl)
    void SetSpeedMode(BYTE byMode)
    {
        m_pMove->bySpeedMode = byMode;
    }

protected:
    // sub_48BFF0 (out in ecx, mover in edx, fElapsed pushed): the step along the direction of
    // the owner at its current speed, at most 160; X / Z below 0.01 become 0. Asserts when the
    // mover is not moving.
    void CalcStep(float* pStep, float fElapsed);

public:
    CGObjMobile*        m_pOwner;           // +04
    GOBJ_MOVE_INFO*     m_pMove;            // +08 the move of the owner (+0x154)
    BOOL                m_bMoving;          // +0C 1 while moving (CGObjMobile slot 304)
};

C_ASSERT(sizeof(CGObjMover) == 0x10);

// ---------------------------------------------------------------------------------------------
// CGObjMoverByCmd (vftable 0xAE8764, 0x10 bytes): move type 0, a direction given by the client.

class CGObjMoverByCmd : public CGObjMover
{
public:
    // CGObjMoverByCmd::ctor (0x48B0B0, __stdcall)
    CGObjMoverByCmd() {}
    // sub_48B110 (deleting vf00 0x48B180)
    virtual ~CGObjMoverByCmd() {}                                           // 0

    // vf02 (0x48C0B0): Refresh, then the owner faces the angle of the move.
    virtual void Refresh();                                                 // 2
    // vf03 (0x48C1B0)
    virtual BOOL GetStep(float fElapsed, float* pStep);                     // 3
    // vf04 (0x48C140): the move copied, the owner faces its angle; moving when flag bit 0.
    virtual BOOL Start(const GOBJ_MOVE_INFO* pInfo);                        // 4
    // vf05 (0x48C0E0): the owner faces the angle, the turn flags cleared.
    virtual void StopTurn(float fAngle);                                    // 5
    // vf06 (0x48C110): the move flags cleared, the owner faces the angle, not moving.
    virtual void Stop(float fAngle);                                        // 6
    // vf07 (0x48B160): the angle of the move.
    virtual float GetAngle();                                               // 7
    // vf08 (0x48B170): one of the turn flags (0xF0) is set.
    virtual BOOL IsTurning();                                               // 8
    virtual BOOL HasArrived() { return 0; }                                 // 9 (0x559C70)
    // vf10 (0x48C1E0): turns by pi per second (0x10 one way, 0x20 the other), 0 .. 2 pi.
    virtual void Turn(float fElapsed);                                      // 10
};

C_ASSERT(sizeof(CGObjMoverByCmd) == 0x10);

// ---------------------------------------------------------------------------------------------
// CGObjMoverByDest (vftable 0xAE8794, 0x20 bytes): move type 1, a destination in a region.

class CGObjMoverByDest : public CGObjMover
{
public:
    // CGObjMoverByDest::ctor (0x48B1A0, __stdcall): the start is not initialised.
    CGObjMoverByDest() {}
    // sub_48B200 (deleting vf00 0x48B250)
    virtual ~CGObjMoverByDest() {}                                          // 0

    // vf02 (0x48C2B0): Refresh, then the owner faces the destination.
    virtual void Refresh();                                                 // 2
    // vf03 (0x48C4E0): the step, cut at the destination; at the destination the owner stops.
    virtual BOOL GetStep(float fElapsed, float* pStep);                     // 3
    // vf04 (0x48C330): a destination in a region next to the owner; refused when it is at
    // most 5 from the current destination while the owner moves.
    virtual BOOL Start(const GOBJ_MOVE_INFO* pInfo);                        // 4
    virtual void StopTurn(float fAngle) {}                                  // 5 (nullsub 0x9BF500)
    // vf06 (0x48C460): the destination becomes the position of the owner, which faces the
    // angle; not moving.
    virtual void Stop(float fAngle);                                        // 6
    // vf07 (0x48C760): the angle of the direction of the owner.
    virtual float GetAngle();                                               // 7
    // vf08 (0x48C6C0): moving and the owner faces more than 5 degrees off the destination.
    virtual BOOL IsTurning();                                               // 8
    // vf09 (0x48C790): within 0.5 of the destination, or past it seen from the start.
    virtual BOOL HasArrived();                                              // 9
    // vf10 (0x48C660): the owner faces the destination (the argument is not used).
    virtual void Turn(float fElapsed);                                      // 10

protected:
    // sub_48C2D0 (__thiscall, edx unused): the region is the region of the owner or one next to
    // it (the X and Z index bytes differ by less than 2).
    BOOL IsRegionNear(WORD wRegionID);

public:
    WORD                m_wStartRegionID;   // +10 the region of the owner at Start
    WORD                m_w12;              // +12
    float               m_vStart[3];        // +14 the position of the owner at Start
};

C_ASSERT(FIELD_OFFSET(CGObjMoverByDest, m_wStartRegionID) == 0x10);
C_ASSERT(FIELD_OFFSET(CGObjMoverByDest, m_vStart) == 0x14);
C_ASSERT(sizeof(CGObjMoverByDest) == 0x20);
