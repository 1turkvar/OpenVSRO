#include "CRTMesh.h"
#include <stdlib.h>
#include <new>

// 0x0C336F0
CRTMesh::CRTMesh()
{
    // The compiler installs the vptr. Clear the borrowed primitive and both owned buffers; m_field10 is
    // seeded to 1.
    m_primitive = 0;
    m_field10 = 1;
    m_field08 = 0;
    m_field0C = 0;
    m_bufferA = 0;
    m_bufferB = 0;
    m_flag1C = 0;
}

// 0x0C33720: reinstall the vptr and free both owned buffers (the borrowed primitive is not released).
CRTMesh::~CRTMesh()
{
    if ( m_bufferA )
    {
        free(m_bufferA);
        m_bufferA = 0;
    }
    if ( m_bufferB )
    {
        free(m_bufferB);
        m_bufferB = 0;
    }
}

// 0x0C34DA0 (vftable slot 1): bind the primitive and allocate the two per-vertex buffers from its vertex
// count. Returns 1 when a primitive is supplied, else 0.
int CRTMesh::Initialize(SMeshPrimitive* primitive)
{
    if ( !primitive )
        return 0;

    m_primitive = primitive;
    SMeshVertexVector* vertexVector = primitive->vertexVector;
    if ( vertexVector )
    {
        char* begin = vertexVector->begin;
        int vertexCount = 0;
        if ( begin )
            vertexCount = (int)((vertexVector->end - begin) / 12);

        int wordCount = 2 * vertexCount;
        m_bufferA = ::operator new(8 * vertexCount);
        unsigned int* words = (unsigned int*)m_bufferA;
        for ( int i = 0; i < wordCount; ++i )
            words[i] = 0;

        char* begin2 = vertexVector->begin;
        int vertexCount2 = 0;
        if ( begin2 )
            vertexCount2 = (int)((vertexVector->end - begin2) / 12);
        m_bufferB = ::operator new(12 * vertexCount2);
    }
    return 1;
}
