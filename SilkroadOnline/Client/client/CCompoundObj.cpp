#include "CCompoundObj.h"

// CCompoundObj wave 1: self-contained leaf vtable slots only. The deferred slots declared in the
// header (AddResource, FindResourceByKey, FindResourceByName, Clear, DispatchAnimationOperation,
// LoadCompoundArchive, SaveCompoundArchive, EnsureAnimationControllers,
// ReleaseEmptyAnimationControllers) have no definition here on purpose: their bodies cross unported
// resource/container classes or need exception-handling funclets, so they stay external vtable
// references until their wave. The destructor, constructor and the ~50 interface operation slots are
// likewise left to later waves (still inherited pure from ICompoundObj).

// slot 4 (0xC1F0A0)
void* CCompoundObj::GetBounds()
{
    return &m_boundsStorage;
}

// slot 5 (0xC25590)
int CCompoundObj::SetPackedOpacity(unsigned char opacity)
{
    int packed = opacity << 24;
    m_packedColor = packed;
    return packed;
}

// slot 6 (0xC1F0B0)
void* CCompoundObj::GetTransform()
{
    return m_pTransform;
}

// slot 8 (0xC1F0C0)
float CCompoundObj::GetAnimationSpeed()
{
    return m_animationSpeed;
}

// slot 16 (0xC253F0)
void CCompoundObj::SetPrimaryFlag(int enable)
{
    if (enable)
        m_flags |= 1u;
    else
        m_flags &= ~1u;
}

// slot 20 (0xC1F2C0)
float* CCompoundObj::GetPosition(float* out)
{
    float* transform = (float*)m_pTransform;
    out[0] = transform[12];
    out[1] = transform[13];
    out[2] = transform[14];
    return out;
}

// slot 21 (0xC255E0)
void CCompoundObj::SetColorComponents(float red, float green, float blue)
{
    m_colorRed = red;
    m_colorGreen = green;
    m_colorBlue = blue;
}

// slot 25 (0xC1F120)
int CCompoundObj::SetAuxiliaryValue(int value)
{
    m_auxiliaryValue = value;
    return value;
}

// slot 28 (0xC255A0)
int CCompoundObj::GetAttachedOperationIndex(void* entry)
{
    if (!m_pSubsystem)
        return -1;
    if (entry)
        return *(int*)((char*)entry + 12);
    return -1;
}

// slot 53 (0xC1F130)
float CCompoundObj::GetYaw()
{
    return m_yaw;
}

// slot 57 (0xC1F150)
char CCompoundObj::GetBehaviorByte()
{
    return (char)m_behaviorByte;
}

// slot 58 (0xC1F160)
char CCompoundObj::SetBehaviorByte(char value)
{
    m_behaviorByte = (BYTE)value;
    return value;
}

// slot 66 (0xC25930)
int CCompoundObj::GetAfterimageFlag()
{
    return m_flags & 0x10;
}

// slot 68 (0xC1F0F0)
void* CCompoundObj::GetGeometryStorage()
{
    return &m_geometryStorage;
}

// slot 69 (0xC1F100)
void* CCompoundObj::GetResourceStorage()
{
    return &m_resourceStorage;
}

// slot 72 (0xC1F110)
void* CCompoundObj::GetModDriver()
{
    return m_pModDriver;
}

// slot 75 (0xC1F140)
int CCompoundObj::ReturnNoSpecialObject()
{
    return 0;
}
