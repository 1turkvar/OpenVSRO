#pragma once

#include <windows.h>
#include <stddef.h>
#include "ICompoundObj.h"

// CCompoundObj (RTTI .?AVCCompoundObj@@, vftable 0xE0D4F4, 80 slots). Direct base ICompoundObj at +0
// (nonvirtual); CCompoundObj shares the +0 vptr and extends the 67-slot interface vftable to 80 slots
// (overrides slots 0..58 and 62..66, inherits the three ReturnZeroForRequest slots 59..61 unchanged,
// and adds 13 new slots 67..79).
//
// WAVE 1 (partial): this file ports the exact object layout plus the self-contained leaf vtable slots
// (simple field accessors/setters with no foreign call and no exception handling). Every other slot is
// left to a later wave:
//   - overridden interface slots whose real bodies cross unported containers / resources / EH are NOT
//     overridden here; they stay the inherited ICompoundObj pure slot (__purecall placeholder), so the
//     80-slot layout is preserved and the real body lands in a later wave. CCompoundObj is therefore
//     still abstract in wave 1 (nothing instantiates it yet).
//   - new slots 67..79 are all declared in slot order to hold their positions; the leaf ones are
//     defined, the rest are declared-only (external vtable refs, bodies in a later wave).
//
// Object layout: the base contributes only the +0 vptr; CCompoundObj's own data begins past it.
// Minimum observed object extent is 0x270 bytes (not a proven sizeof; the exact tail is unresolved),
// so no sizeof is asserted. Only the field offsets the dump proves are modelled and asserted; every
// gap is raw padding of unresolved state, never invented fields.
class CCompoundObj : public ICompoundObj
{
public:
    // --- overrides of ICompoundObj interface slots (self-contained leaf members, wave 1) ---

    // slot 4 (0xC1F0A0): return a pointer to the inline bounds/transform storage at +0xB0.
    virtual void* GetBounds();
    // slot 5 (0xC25590): pack the low byte of opacity into bits 24..31 of the color word at +0x4C.
    virtual int SetPackedOpacity(unsigned char opacity);
    // slot 6 (0xC1F0B0): return the transform pointer stored at +0xAC.
    virtual void* GetTransform();
    // slot 8 (0xC1F0C0): load the animation-speed float at +0x1B0 into ST0 (float return).
    virtual float GetAnimationSpeed();
    // slot 16 (0xC253F0): set (argument nonzero) or clear bit 0 of the flags word at +0x48.
    virtual void SetPrimaryFlag(int enable);
    // slot 20 (0xC1F2C0): copy the three position floats from the transform (+0xAC)[12..14] into out.
    virtual float* GetPosition(float* out);
    // slot 21 (0xC255E0): store the three color-component floats at +0x14/+0x18/+0x1C.
    virtual void SetColorComponents(float red, float green, float blue);
    // slot 25 (0xC1F120): store value at +0x1E4 and return it.
    virtual int SetAuxiliaryValue(int value);
    // slot 28 (0xC255A0): if the subsystem (+0xF8) is absent return -1; else if entry is non-null
    // return *(entry+12); otherwise -1.
    virtual int GetAttachedOperationIndex(void* entry);
    // slot 53 (0xC1F130): load the yaw float at +0x1B4 into ST0 (float return).
    virtual float GetYaw();
    // slot 57 (0xC1F150): return the behavior byte at +0x1B8 (AL; upper EAX untouched).
    virtual char GetBehaviorByte();
    // slot 58 (0xC1F160): store the low byte of value at +0x1B8 and return it.
    virtual char SetBehaviorByte(char value);
    // slot 66 (0xC25930): return bit 4 (0x10) of the flags word at +0x48.
    virtual int GetAfterimageFlag();

    // --- new CCompoundObj slots 67..79 (appended after the 67 interface slots), in slot order ---

    // slot 67 (0xC32680) AddResource: DEFERRED - crosses unported resource containers; declared to
    // hold the slot, body in a later wave.
    virtual int AddResource(void* resource);
    // slot 68 (0xC1F0F0): return a pointer to the inline storage at +0x94.
    virtual void* GetGeometryStorage();
    // slot 69 (0xC1F100): return a pointer to the inline storage at +0x88.
    virtual void* GetResourceStorage();
    // slot 70 (0xC2BB40) FindResourceByKey: DEFERRED - tree lookup across unported containers.
    virtual void* FindResourceByKey(int key);
    // slot 71 (0xC2A2B0) FindResourceByName: DEFERRED - string lookup across unported containers.
    virtual void* FindResourceByName(const char* name);
    // slot 72 (0xC1F110): return the mod-driver/controller pointer stored at +0x110.
    virtual void* GetModDriver();
    // slot 73 (0xC2EDC0) Clear: DEFERRED - tears down unported resources with EH.
    virtual void Clear();
    // slot 74 (0xC253A0) DispatchAnimationOperation: DEFERRED - calls a resource virtual slot.
    virtual int DispatchAnimationOperation();
    // slot 75 (0xC1F140): return 0 (no special object); ignores the receiver.
    virtual int ReturnNoSpecialObject();
    // slot 76 (0xC2FA70) LoadCompoundArchive: DEFERRED - archive read with EH + unported helpers.
    virtual int LoadCompoundArchive(void* archive);
    // slot 77 (0xC2CBB0) SaveCompoundArchive: DEFERRED - archive write with EH + unported helpers.
    virtual int SaveCompoundArchive(void* archive);
    // slot 78 (0xC2B930) EnsureAnimationControllers: DEFERRED - allocates across unported resources.
    virtual int EnsureAnimationControllers();
    // slot 79 (0xC2A000) ReleaseEmptyAnimationControllers: DEFERRED - releases unported resources.
    virtual int ReleaseEmptyAnimationControllers();

public:
    // Object layout. Offsets are absolute from the object start (the +0 vptr is the ICompoundObj
    // subobject). Only proven fields are named; each gap is unresolved state kept as raw padding.
    BYTE   m_pad04[0x14 - 0x04];     // +0x04..+0x13 unresolved
    float  m_colorRed;               // +0x14
    float  m_colorGreen;             // +0x18
    float  m_colorBlue;              // +0x1C
    BYTE   m_pad20[0x48 - 0x20];     // +0x20..+0x47 unresolved
    DWORD  m_flags;                  // +0x48 (bit0 primary, bit4 afterimage)
    DWORD  m_packedColor;            // +0x4C
    BYTE   m_pad50[0x88 - 0x50];     // +0x50..+0x87 unresolved
    BYTE   m_resourceStorage[0x94 - 0x88];   // +0x88 inline storage (GetResourceStorage returns &this+0x88)
    BYTE   m_geometryStorage[0xAC - 0x94];   // +0x94 inline storage (GetGeometryStorage returns &this+0x94)
    void*  m_pTransform;             // +0xAC
    BYTE   m_boundsStorage[0xF8 - 0xB0];     // +0xB0 inline bounds/transform storage (GetBounds returns &this+0xB0)
    void*  m_pSubsystem;             // +0xF8
    BYTE   m_padFC[0x110 - 0xFC];    // +0xFC..+0x10F unresolved
    void*  m_pModDriver;             // +0x110
    BYTE   m_pad114[0x1B0 - 0x114];  // +0x114..+0x1AF unresolved
    float  m_animationSpeed;         // +0x1B0
    float  m_yaw;                    // +0x1B4
    BYTE   m_behaviorByte;           // +0x1B8
    BYTE   m_pad1B9[0x1E4 - 0x1B9];  // +0x1B9..+0x1E3 unresolved
    DWORD  m_auxiliaryValue;         // +0x1E4
    BYTE   m_pad1E8[0x270 - 0x1E8];  // +0x1E8..+0x26F unresolved tail (0x270 is a minimum, not a proven sizeof)
};

C_ASSERT(offsetof(CCompoundObj, m_colorRed)      == 0x14);
C_ASSERT(offsetof(CCompoundObj, m_colorGreen)    == 0x18);
C_ASSERT(offsetof(CCompoundObj, m_colorBlue)     == 0x1C);
C_ASSERT(offsetof(CCompoundObj, m_flags)         == 0x48);
C_ASSERT(offsetof(CCompoundObj, m_packedColor)   == 0x4C);
C_ASSERT(offsetof(CCompoundObj, m_resourceStorage) == 0x88);
C_ASSERT(offsetof(CCompoundObj, m_geometryStorage) == 0x94);
C_ASSERT(offsetof(CCompoundObj, m_pTransform)    == 0xAC);
C_ASSERT(offsetof(CCompoundObj, m_boundsStorage) == 0xB0);
C_ASSERT(offsetof(CCompoundObj, m_pSubsystem)    == 0xF8);
C_ASSERT(offsetof(CCompoundObj, m_pModDriver)    == 0x110);
C_ASSERT(offsetof(CCompoundObj, m_animationSpeed) == 0x1B0);
C_ASSERT(offsetof(CCompoundObj, m_yaw)           == 0x1B4);
C_ASSERT(offsetof(CCompoundObj, m_behaviorByte)  == 0x1B8);
C_ASSERT(offsetof(CCompoundObj, m_auxiliaryValue) == 0x1E4);
