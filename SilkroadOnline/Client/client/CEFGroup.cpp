#include "CEFGroup.h"

// ==================================================================================================
// CEFGroup (G911 seed). One effect group inside a CEFUpdater's effect hierarchy. See CEFGroup.h for the
// recovered layout and the foreign chunk/element views. This file ports the non-deleting destructor,
// RequestRetirement, OnRetirementReady, SetFlag16 and ResetCursors exactly from the seed bodies, plus
// the intrusive CEELinkedList<CEFGroup>::RemoveNode helper (0xC87410) the retirement path calls. There
// is no CEFGroup constructor among the seeds, so none is defined here.
// ==================================================================================================

// The embedded CEELinkedList<CEFElement> vftable (0xE0EB9C), reinstalled by the destructor. Same global
// CEFUpdater.cpp installs into its three element lists; declared extern here (unresolved in the FAST
// client_lib, which is a .lib with no exe link).
extern char g_CEELinkedListElementVtbl_E0EB9C;   // 0xE0EB9C  CEELinkedList<CEFElement>::`vftable'

// --------------------------------------------------------------------------------------------------
// CEELinkedList<CEFGroup>::RemoveNode (0xC87410). An intrusive doubly linked list whose prev/next links
// live inside each node at the list's runtime-selected byte offsets (SCEFUpdaterShortList::prevOffset /
// nextOffset). It is shared by the two group lists this file unlinks from (the updater's group list and
// the source element's group list), which thread CEFGroup nodes through different link-field pairs, so
// the offsets are read from the control block rather than hard-coded. Returns the removed node's next
// link. The byte arithmetic is confined to these runtime-selected intrusive links.
// BUG(CL-EFG-0001): the count is decremented unconditionally, with no membership or zero-count check,
// and the removed node's own links are left intact; repeated unlinking underflows the count.
static SCEFUpdaterGroup* RemoveGroupNode(SCEFUpdaterShortList<SCEFUpdaterGroup>& list,
                                         SCEFUpdaterGroup* node)
{
    BYTE* raw = reinterpret_cast<BYTE*>(node);
    SCEFUpdaterGroup*& nodePrev = *reinterpret_cast<SCEFUpdaterGroup**>(raw + list.prevOffset);
    SCEFUpdaterGroup*& nodeNext = *reinterpret_cast<SCEFUpdaterGroup**>(raw + list.nextOffset);

    --list.count;
    if (node == list.head)
        list.head = nodeNext;
    if (node == list.tail)
        list.tail = nodePrev;
    if (nodePrev != NULL)
        *reinterpret_cast<SCEFUpdaterGroup**>(reinterpret_cast<BYTE*>(nodePrev) + list.nextOffset) = nodeNext;
    if (nodeNext != NULL)
        *reinterpret_cast<SCEFUpdaterGroup**>(reinterpret_cast<BYTE*>(nodeNext) + list.prevOffset) = nodePrev;
    return nodeNext;
}

// Climb the ancestor chain "depth" levels: each step moves from an element to its group's source element
// (element->group->m_sourceElement). A depth of 0 selects nothing; a depth of 1 selects the start element
// without climbing; a depth of N > 1 performs N-1 climbs. A negative depth behaves like 1 (no climb) for
// the callers that pass this helper; the signed-count caller handles negatives separately.
// BUG(CL-EFG-0002): a chain shorter than the requested depth dereferences null; there is no bounds check.
static SCEFGroupElement* SelectAncestorSource(SCEFGroupElement* start, int depth)
{
    if (depth == 0)
        return NULL;
    SCEFGroupElement* cursor = start;
    for (int remaining = depth - 1; remaining > 0; --remaining)
        cursor = cursor->group->m_sourceElement;
    return cursor;
}

// 0xC88390. Non-deleting destructor: reinstalls the embedded CEELinkedList<CEFElement> vptr (the primary
// CEERefObject vptr is reinstalled by the compiler-generated base destructor). No traversal, no frees.
// BUG(CL-EFG-0003): teardown does not release the element list contents; ownership is handled elsewhere.
CEFGroup::~CEFGroup()
{
    m_elements.listVptr = reinterpret_cast<DWORD*>(&g_CEELinkedListElementVtbl_E0EB9C);
}

// slot 1, 0xC879B0. Mark retirement requested, unlink this group from the owning updater's group list
// and from the source element's group list, then, if no references remain, dispatch retirement (which
// may recycle this group, so it is the terminal operation).
char CEFGroup::RequestRetirement()
{
    m_retirementRequested = 1;
    RemoveGroupNode(m_updater->groups, reinterpret_cast<SCEFUpdaterGroup*>(this));
    RemoveGroupNode(m_sourceElement->groups, reinterpret_cast<SCEFUpdaterGroup*>(this));

    if (m_referenceCount == 0)
    {
        m_retirementDispatched = 1;
        OnRetirementReady();   // slot 2; terminal (can recycle this group)
    }
    // The original leaves a return-register residue; the readable override uses the base return-1
    // convention (the result is not consumed by any seed caller).
    return 1;
}

// slot 2, 0xC879F0. Release one reference on the source element; when it reaches zero and had requested
// retirement, dispatch its retirement hook. Then recycle this group through its pool-chunk sub-object.
// BUG(CL-EFG-0004): the source element's reference count is decremented without a zero check; releasing
// at zero wraps to 0xFFFFFFFF. Dispatch requires the requested flag to equal exactly 1, not merely be set.
void CEFGroup::OnRetirementReady()
{
    SCEFGroupElement* source = m_sourceElement;
    unsigned int previousCount = source->referenceCount;
    --source->referenceCount;
    if (previousCount == 1 && source->retirementRequested == 1)
    {
        source->retirementDispatched = 1;
        source->vftable->OnRetirementReady(source);
    }
    m_chunk.vftable->Recycle(&m_chunk);   // slot 0; returns this group to its pool (terminal)
}

// slot 3, 0xC88380. Store the flag byte verbatim and return it.
// BUG(CL-EFG-0005): the input byte is stored without boolean normalization (values other than 0/1 pass).
char CEFGroup::SetFlag16(char value)
{
    m_flag16 = static_cast<unsigned char>(value);
    return value;
}

// slot 4, 0xC86DB0. Select the four transform-source cursors by climbing the ancestor chain the number
// of levels the owner object requests, refresh the negative-depth marker, and zero the elapsed timer.
// The two position cursors and the displacement cursor treat any nonzero depth (even negative) as "start
// element, climb if > 1"; only the matrix-transform depth uses a signed test and records negativity.
void CEFGroup::ResetCursors()
{
    SCEFUpdaterOwner* owner = m_updater->owner;
    m_flag16 = 0;

    m_positionAnchor    = SelectAncestorSource(m_sourceElement, owner->positionAnchorDepth);     // +0x168
    m_positionTransform = SelectAncestorSource(m_sourceElement, owner->positionTransformDepth);  // +0x158

    m_negative15C = 0;
    int matrixDepth = owner->matrixTransformDepth;   // +0x15C, signed
    if (matrixDepth <= 0)
    {
        m_matrixTransform = NULL;
        if (matrixDepth < 0)
            m_negative15C = 1;
    }
    else
    {
        m_matrixTransform = SelectAncestorSource(m_sourceElement, matrixDepth);
    }

    m_displacementTransform = SelectAncestorSource(m_sourceElement, owner->displacementTransformDepth); // +0x160
    m_elapsed = 0.0f;
}
