#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"
#include "SEFRenderStates.h"

class IEESaveArchive;
class CJArchiveFm;

// SEFRenderData (no RTTI; 0x34). What a stored effect node draws with: its render states and its
// render resources - per entry a shape resource and the stored objects (effect files) it uses, both
// held as handles of the EasyFx resource caches (by name in the files). Embedded in CEFStoredObject
// at +0x1A4 (constructor 0xCC33C0 inline there, destructor 0xCC2A90).
struct SEFRenderData
{
    // One resource entry (operator new(0x14)).
    struct SResource
    {
        SResource()
            : hShape(0)
        {
        }

        // 0xCBCDC0: the handles released, then the list storage.
        ~SResource()
        {
            ReleaseHandles();
        }

        DWORD                   hShape;     // +00 shape resource (cache 0x01119EF8 / names 0x01119FB4)
        LVector<DWORD>::Type    hObjects;   // +04 stored objects (cache 0x01119ED0 / names 0x01119FA8)

        // 0xCBCC70: release the shape and every object handle and empty the list.
        void ReleaseHandles();
    };

    SEFRenderData()
    {
        states.SetDefaults();
    }

    // 0xCC2A90
    ~SEFRenderData();

    // 0xCBCEB0: default states; every resource entry released (its handles first).
    void Reset();

    // 0xCBF310: a new resource entry with the shape of that name (no textures yet), appended.
    SResource* AddResource(LString& shapeName);

    SEFRenderStates                 states;     // +00
    LVector<SResource*>::Type       resources;  // +24
};

C_ASSERT(sizeof(SEFRenderData::SResource) == 0x14);
C_ASSERT(offsetof(SEFRenderData, resources) == 0x24);
C_ASSERT(sizeof(SEFRenderData) == 0x34);

// 0xCC2380: the 36 state bytes, the entry count, then every entry (0xCC2270: the shape name, the
// object count and every object name 0xCC21C0).
IEESaveArchive& operator<<(IEESaveArchive& archive, SEFRenderData& data);

// 0xCC3400: the counterpart (0xCC32B0 per entry, 0xCC2DE0 per object); a CullMode of 2 is read as 3.
CJArchiveFm& operator>>(CJArchiveFm& archive, SEFRenderData& data);
