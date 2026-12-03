#include "client/CRTBone.h"
#include "client/CPrimNode.h"   // the source primitive's real type (its pose triple at +0x20)

// --- shared transform helpers (free functions / foreign-owner methods; unresolved externs in the FAST
// --- client_lib, they resolve when their own objects are ported) ----------------------------------
// 0xBF9CC0: build a rotation matrix from a quaternion (upper 3x3 + identity row3). CPrimBranch.cpp keeps
// the same routine under its decompiler name sub_BF9CC0; here it is used with its recovered signature.
extern void QuatToMatrix(D3DXMATRIX* pOut, const float quat[4]);
// 0xBFC120: slerp the receiver quaternion toward another (shortest arc, eps 1e-6), in place.
extern void (__thiscall* QuatSlerp)(float* pSelfQuat, const float* pOtherQuat, float t);
// STransform7::Interpolate 0xBFC280: lerp the receiver's translation and slerp its quaternion toward
// `pOther` by `t` (uses 0xBFC120 for the quaternion), in place.
extern void (__thiscall* Transform7_Interpolate)(STransform7* pSelf, float t, const STransform7* pOther);
// 0x49E490: the engine assert dialog (ported). Reproduces the RTSkeleton.cpp scale assert.
extern char BSAssertDialog(int nLine, const char* pszFile, const char* pszFormat, ...);

// 0x111316C: a shared 64-byte scratch matrix (slot 0 of the stride-64 matrix array CFrustum.cpp documents).
extern D3DXMATRIX g_sharedScratchMatrix;

// D3DXMatrixMultiply (d3dx9) is the library routine the import thunk 0xAA37F1 forwards to: out = M1 * M2.

// Build a local pose matrix from a transform's quaternion and translation. Inlined in the originals'
// mode-0/mode-1 pose builders; factored here for readability.
static void BuildQuatPose(D3DXMATRIX& out, const STransform7& transform)
{
    QuatToMatrix(&out, transform.quat);
    out.m[3][0] = transform.trans[0];
    out.m[3][1] = transform.trans[1];
    out.m[3][2] = transform.trans[2];
}

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xC51BA0
CRTBone::CRTBone()
{
    // CRTSocket() has run (vftable, empty child list / ani-state map, identity transforms, pose triple,
    // flags 0, scale 1, kind 0). This ctor finishes the bone-specific state.
    m_kind = 1;
    m_bracketName = 0;      // CRTBone clears the recycled bracket byte (CRTDummy leaves it stale)
    m_animWeight = 0.0f;
    m_pendingWeight = 0.0f;
    m_attachMode = 0;
    m_fieldA4 = 0.0f;
    m_fieldA8 = 0.0f;
    m_fieldAC = 0.0f;
    m_fieldB0 = 1.0f;
}

// slot 0 (0xC51E60): the base CRTSocket destructor (virtual) does all teardown; the compiler emits the
// scalar deleting thunk (free(this) when flags bit0 is set). No own members to release.
CRTBone::~CRTBone()
{
}

// ------------------------------------------------------------------------------------------------
// Blend layers (m_transformB = pending, m_transformA = committed)
// ------------------------------------------------------------------------------------------------

// slot 2 (0xC48E30)
void CRTBone::BlendTransform(float weight, const STransform7* pTransform)
{
    if (m_pendingWeight == 0.0f)
    {
        m_transformB = *pTransform;     // first layer of the frame: copy it in
        m_pendingWeight = weight;
    }
    else
    {
        float f = weight / (m_pendingWeight + weight);
        // translation lerp: B.trans += (t.trans - B.trans) * f
        m_transformB.trans[0] += (pTransform->trans[0] - m_transformB.trans[0]) * f;
        m_transformB.trans[1] += (pTransform->trans[1] - m_transformB.trans[1]) * f;
        m_transformB.trans[2] += (pTransform->trans[2] - m_transformB.trans[2]) * f;
        QuatSlerp(m_transformB.quat, pTransform->quat, f);   // 0xBFC120 slerp toward the new layer
        m_pendingWeight += weight;
    }
}

// slot 4 (0xC47A10)
void CRTBone::ResetBlend(char bOnlyDirty)
{
    if (!bOnlyDirty || (m_flags & 1))
    {
        m_animWeight = 0.0f;
        m_pendingWeight = 0.0f;
    }
}

// slot 5 (0xC48EF0)
void CRTBone::FlushBlend(char bOnlyDirty)
{
    if (!bOnlyDirty || (m_flags & 1))
    {
        float headroom = 1.0f - m_animWeight;
        float pending = m_pendingWeight < headroom ? m_pendingWeight : headroom;  // clamp to 1.0 total
        if (pending > 0.0f)
        {
            if (m_animWeight == 0.0f)
            {
                m_transformA = m_transformB;      // nothing committed yet: adopt the pending layer
                m_animWeight = pending;
            }
            else
            {
                Transform7_Interpolate(&m_transformA, pending / (m_animWeight + pending), &m_transformB);
                m_animWeight += pending;
            }
            m_pendingWeight = 0.0f;
        }
    }
}

// ------------------------------------------------------------------------------------------------
// Pose computation (pose[0] local, pose[1] model, pose[2] skin)
// ------------------------------------------------------------------------------------------------

// 0xC49F20: attach mode 0 -- committed local transform, chained through the attachment parent's model.
void CRTBone::ComputePoseNormal()
{
    CPrimNode* pPrim = reinterpret_cast<CPrimNode*>(m_pPrimitive);
    if (m_animWeight == 0.0f)
        m_pPose[0] = pPrim->m_pPose[0];             // no committed animation: the primitive's rest local
    else
        BuildQuatPose(m_pPose[0], m_transformA);

    if (m_pParent)
        D3DXMatrixMultiply(&m_pPose[1], &m_pPose[0], &m_pParent->m_pPose[1]);  // local * parent model
    else
        m_pPose[1] = m_pPose[0];

    D3DXMatrixMultiply(&m_pPose[2], &pPrim->m_pPose[2], &m_pPose[1]);          // prim skin * model (0xAA37F1)
}

// 0xC48FE0: attach mode 1 -- attached to an external socket; chains through the parent's skin pose.
void CRTBone::ComputePoseAttached()
{
    CPrimNode* pPrim = reinterpret_cast<CPrimNode*>(m_pPrimitive);
    if (m_animWeight == 0.0f)
        m_pPose[0] = pPrim->m_pPose[0];
    else
        BuildQuatPose(m_pPose[0], m_transformA);

    // BUG(CL-1005): m_pParent is dereferenced unconditionally here -- attach mode assumes a parent socket.
    g_sharedScratchMatrix = m_pParent->m_pPose[2];                 // parent skin pose...
    g_sharedScratchMatrix.m[3][0] = m_pParent->m_pPose[1].m[3][0]; // ...with the parent model translation
    g_sharedScratchMatrix.m[3][1] = m_pParent->m_pPose[1].m[3][1];
    g_sharedScratchMatrix.m[3][2] = m_pParent->m_pPose[1].m[3][2];

    D3DXMatrixMultiply(&m_pPose[1], &m_pPose[0], &g_sharedScratchMatrix);
    D3DXMatrixMultiply(&m_pPose[2], &pPrim->m_pPose[2], &m_pPose[1]);
}

// 0xC4A180
void CRTBone::ApplyScale()
{
    if (!m_pWorldMatrix)
    {
        // RTSkeleton.cpp line 492: the world matrix must exist before the scaled pose is written into it.
        const char* name = "";
        if (m_pPrimitive)
        {
            typedef const LString* (__thiscall* FnGetName)(SPrimSocketDesc* self);
            FnGetName getName = reinterpret_cast<FnGetName>(m_pPrimitive->vftable[2]);
            name = getName(m_pPrimitive)->c_str();
        }
        BSAssertDialog(492, "RTSkeleton.cpp", "(%s) - %d, %f", name, m_flags, m_scale);
    }

    CPrimNode* pPrim = reinterpret_cast<CPrimNode*>(m_pPrimitive);
    D3DXMATRIX scaled = m_pPose[1];                 // the model pose, scaled by m_scale on its axes
    for (int row = 0; row < 3; ++row)
    {
        scaled.m[row][0] *= m_scale;
        scaled.m[row][1] *= m_scale;
        scaled.m[row][2] *= m_scale;
    }
    D3DXMatrixMultiply(m_pWorldMatrix, &scaled, &pPrim->m_pPose[2]);   // world = scaled model * prim skin
}

// ------------------------------------------------------------------------------------------------
// Frame update
// ------------------------------------------------------------------------------------------------

// slot 6 (0xC4AB50)
void CRTBone::UpdateTransform()
{
    switch (m_attachMode)
    {
    case 0: ComputePoseNormal();   break;
    case 1: ComputePoseAttached(); break;
    }
    if (m_flags & 2)
        ApplyScale();
}

// slot 3 (0xC4BC20)
void CRTBone::UpdateTransformRecursive(char bOnlyDirty)
{
    if (!bOnlyDirty || (m_flags & 1))
    {
        switch (m_attachMode)
        {
        case 0: ComputePoseNormal();   break;
        case 1: ComputePoseAttached(); break;
        }
        if ((m_flags & 2) && !bOnlyDirty)
            ApplyScale();

        for (LList<CRTSocket*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it)
            (*it)->UpdateTransformRecursive(bOnlyDirty);   // virtual slot 3 (CRTBone or CRTDummy child)
    }
}

// 0xC4BCB0: scaled variant called by a CRTBranch-side method (0xC4BFF0). The normal-mode local transform
// is pre-scaled by `scale` and the model pose skips the parent multiply.
void CRTBone::UpdateTransformScaled(char bOnlyDirty, float scale, char bRecurse)
{
    if (m_attachMode == 1)
    {
        ComputePoseAttached();
    }
    else
    {
        CPrimNode* pPrim = reinterpret_cast<CPrimNode*>(m_pPrimitive);
        if (m_animWeight == 0.0f)
            m_pPose[0] = pPrim->m_pPose[0];
        else
            BuildQuatPose(m_pPose[0], m_transformA);

        if (scale != 1.0f)
        {
            for (int row = 0; row < 3; ++row)   // scale the three axes...
            {
                m_pPose[0].m[row][0] *= scale;
                m_pPose[0].m[row][1] *= scale;
                m_pPose[0].m[row][2] *= scale;
            }
            m_pPose[0].m[3][0] *= scale;        // ...and the translation
            m_pPose[0].m[3][1] *= scale;
            m_pPose[0].m[3][2] *= scale;
        }

        m_pPose[1] = m_pPose[0];                // scaled path uses the local pose directly as the model
        D3DXMatrixMultiply(&m_pPose[2], &pPrim->m_pPose[2], &m_pPose[1]);
    }

    if ((m_flags & 2) && !bOnlyDirty)
        ApplyScale();
    if (bRecurse)
    {
        for (LList<CRTSocket*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it)
            (*it)->UpdateTransformRecursive(bOnlyDirty);
    }
}
