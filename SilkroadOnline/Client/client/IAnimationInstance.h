#pragma once

#include "BSLib/PoolStl.h"   // LString

// IAnimationInstance - the opaque engine animation-instance interface that CCObjAnimation wraps
// (m_pAnim). The concrete class lives in the engine animation module and is not ported here; only the
// vtable slots CCObjAnimation actually calls are modeled, named by their recovered slot index. The
// slot indices in the comments are the engine vtable positions (byte offset / 4); they are kept as
// documentation because this interface is never instantiated in this module. The float arguments'
// roles are not recovered, so they carry neutral parameter names.
class IAnimationInstance
{
public:
    virtual void   Slot3Apply(int nValue) = 0;                               // slot 3
    virtual float* GetBoundingBox() = 0;                                     // slot 4  -> float[6] AABB
    virtual int*   GetTransform() = 0;                                       // slot 6  -> matrix
    virtual void   Slot10SetState(int nValue) = 0;                           // slot 10
    virtual void   Slot12SetScale(float fValue) = 0;                         // slot 12
    virtual double SetBlendTime(int nContext, int nValue, float fValue) = 0; // slot 14 -> double
    virtual int    AttachResource(int nValue, int nZero1, int nZero2) = 0;   // slot 15
    virtual int    GetState() = 0;                                           // slot 17
    virtual void   Refresh() = 0;                                            // slot 27
    virtual int    GetHandleKind(int hHandle) = 0;                           // slot 28 -> -1/0/1
    virtual int    Play(int hHandle, float fParamA, float fParamB, float fParamC, float fParamD) = 0;      // slot 29
    virtual int    PlayBlend(int hHandle, float fParamA, float fParamB, float fParamC, float fParamD) = 0; // slot 30
    virtual int    FindAnimation(int nKind, LString* pName, int nIndex) = 0;                               // slot 42
    virtual void   SetHandleX(int hHandle, int nValue) = 0;                  // slot 46
    virtual void   SetHandleY(int hHandle, int nValue) = 0;                  // slot 47
    virtual void   SetHandleSpeed(int hHandle, float fSpeed) = 0;            // slot 48
    virtual int    PlayChannel(int nChannel, int hHandle, float fParamA, float fParamB, float fParamC, float fParamD) = 0; // slot 55
    virtual int    GetKey() = 0;                                             // slot 56 (release-path key)
    virtual void   Detach(int nValue) = 0;                                   // slot 61
};
