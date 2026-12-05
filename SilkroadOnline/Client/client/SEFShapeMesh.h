#pragma once

#include <windows.h>
#include <stddef.h>

struct SEFVertex;

// SEFShapeMesh (no RTTI; the shape resource of the EasyFx shape cache 0x01119EF8, unported; the
// handle SEFRenderData::SResource::hShape points at it). The prefix CEFElement::RenderMesh reads:
// the vertices and the triangle-list indices of the shape.
struct SEFShapeMesh
{
    DWORD       dw00;           // +0x00 not read by the renderer
    SEFVertex*  pVertices;      // +0x04
    WORD        nVertices;      // +0x08
    WORD        w0A;            // +0x0A
    WORD*       pIndices;       // +0x0C
    WORD        nIndices;       // +0x10
    WORD        w12;            // +0x12
};

C_ASSERT(offsetof(SEFShapeMesh, nVertices) == 0x08);
C_ASSERT(offsetof(SEFShapeMesh, pIndices)  == 0x0C);
C_ASSERT(offsetof(SEFShapeMesh, nIndices)  == 0x10);
C_ASSERT(sizeof(SEFShapeMesh) == 0x14);
