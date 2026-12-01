#include "CEEGlobalData.h"

// Deferred VC8 tree/allocator helpers from other batches. The thiscall ones (receiver in ECX, recovered
// from the call-site asm) are declared as __thiscall function pointers because VC8 rejects __thiscall on
// a free function. Each keeps its sub_<ADDR> linkage symbol (owner is a library template, not a game
// class) with its resolved role in the comment.
extern SEETreeNode* (__thiscall* sub_CA3D00)(SEEStlTree* tree);          // 0x0CA3D00 lib:stl - allocate+init a node
extern void         (__thiscall* sub_CA5620)(CEEGlobalData* self);       // 0x0CA5620 free - erase-all helper
extern void         (__thiscall* sub_CA59D0)(SEEStlTree* tree, void* outIter,
                                             SEEStlTree* tree2, SEETreeNode* node,
                                             SEEStlTree* tree3, SEETreeNode* head); // 0x0CA59D0 free - recursive erase
extern void*        sub_402AE0(void* block, unsigned int bytes);         // 0x0402AE0 CPoolAlloc::Deallocate (sized free)

// 0x0CA8280
CEEGlobalData::CEEGlobalData(int contextValue)
{
    // The compiler installs the vptr. Store the argument, then build an empty tree: allocate the head
    // sentinel through the tree allocator, mark it nil, and self-link its three node pointers. The node
    // count and the leading field are zeroed last.
    m_contextValue = contextValue;

    SEETreeNode* head = sub_CA3D00(&m_tree);
    m_tree.head = head;
    head->isnil = 1;
    head->parent = head;
    head->left = head;
    head->right = head;
    m_tree.size = 0;
    m_field04 = 0;
}

// 0x0CA7A60
CEEGlobalData::~CEEGlobalData()
{
    // Reinstall the vptr, run the erase-all helper, recursively erase the subtree, then free the head
    // sentinel (a 48-byte block) and clear the head/size fields. The recursive erase takes an output
    // iterator whose slot the original seeds with `this`.
    sub_CA5620(this);

    SEETreeNode* head = m_tree.head;
    void* eraseScratch = this;
    sub_CA59D0(&m_tree, &eraseScratch, &m_tree, head->left, &m_tree, head);

    sub_402AE0(m_tree.head, 48);
    m_tree.head = 0;
    m_tree.size = 0;
}
