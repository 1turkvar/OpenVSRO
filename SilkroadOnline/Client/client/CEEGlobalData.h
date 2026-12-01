#pragma once

#include <windows.h>
#include <stddef.h>

// CEEGlobalData (RTTI .?AVCEEGlobalData@@, primary vftable 0xE0F52C with one slot - the scalar
// deleting destructor). Root class, no base. It owns one VC8 std::map/set-style red-black tree whose
// control block is embedded at +0x0C. The constructor and destructor only manage the tree's head
// sentinel node and node count; the mapped value type is never touched by these members (inserts and
// lookups live in other, un-dumped members), so it is modelled as an opaque node payload. Extent 0x18.

// A red-black tree node (VC8 layout): links first, then the value payload, then the colour and the
// is-nil marker. The constructor self-links the head sentinel and sets its is-nil flag; the destructor
// frees it as a 48-byte block, which fixes the node size.
struct SEETreeNode
{
    SEETreeNode*  left;          // +0x00
    SEETreeNode*  parent;        // +0x04
    SEETreeNode*  right;         // +0x08
    unsigned char value[0x20];   // +0x0C - opaque mapped value (type not established by G61)
    unsigned char color;         // +0x2C
    unsigned char isnil;         // +0x2D - 1 on the head sentinel
    unsigned char pad[2];        // +0x2E
};
C_ASSERT(offsetof(SEETreeNode, isnil) == 0x2D);
C_ASSERT(sizeof(SEETreeNode) == 0x30);

// The embedded VC8 _Tree control block: a (stateless) comparator/allocator slot, the head sentinel,
// and the node count.
struct SEEStlTree
{
    void*        comparator;     // +0x00 (object +0x0C)
    SEETreeNode* head;           // +0x04 (object +0x10)
    unsigned int size;           // +0x08 (object +0x14)
};

class CEEGlobalData
{
public:
    CEEGlobalData(int contextValue);                    // 0x0CA8280
    virtual ~CEEGlobalData();                            // 0x0CA7A60 (vftable slot 0 via the thunk)

    // vptr occupies +0x00.
    int        m_field04;        // +0x04 - zeroed by the constructor; meaning not established
    int        m_contextValue;   // +0x08 - the constructor's argument, stored verbatim
    SEEStlTree m_tree;           // +0x0C - owned red-black tree (head +0x10, size +0x14)
};

C_ASSERT(offsetof(CEEGlobalData, m_field04)      == 0x04);
C_ASSERT(offsetof(CEEGlobalData, m_contextValue) == 0x08);
C_ASSERT(offsetof(CEEGlobalData, m_tree)         == 0x0C);
C_ASSERT(offsetof(CEEGlobalData, m_tree.head)    == 0x10);
C_ASSERT(offsetof(CEEGlobalData, m_tree.size)    == 0x14);
// Proven minimum extent 0x18; no trailing field is proven.
C_ASSERT(sizeof(CEEGlobalData) == 0x18);
