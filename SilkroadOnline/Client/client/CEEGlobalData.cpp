#include "CEEGlobalData.h"
#include "BSLib/PoolAlloc.h"   // CPoolAlloc<false>::Deallocate (the unlocked pool, 0x402AE0)

// Deferred VC8 red-black-tree helpers from other batches. The owning class is a library tree template
// (not a game class) whose mapped value type is NOT established by G61, so the tree stays modelled as the
// typed SEETreeNode/SEEStlTree structs in the header rather than an invented LMap<K,V> instantiation.
// VC8 rejects __thiscall on a free function, so the thiscall callees (receiver in ECX, recovered from the
// call-site asm) are declared as __thiscall function pointers.
extern SEETreeNode* (__thiscall* AllocateAndInitializeTreeNode)(SEEStlTree* tree);  // 0x0CA3D00 lib:stl - allocate and initialise a node
extern void         (__thiscall* ClearMapFreeValues)(CEEGlobalData* self);          // 0x0CA5620 free - erase-all, releasing mapped values
extern void         (__thiscall* EraseTreeRange)(SEEStlTree* tree, void* outIter,
                                             SEEStlTree* tree2, SEETreeNode* node,
                                             SEEStlTree* tree3, SEETreeNode* head);  // 0x0CA59D0 free - recursive subtree erase

// 0x0CA8280
CEEGlobalData::CEEGlobalData(int contextValue)
{
    // The compiler installs the vptr. Store the argument, then build an empty tree: allocate the head
    // sentinel through the tree allocator, mark it nil, and self-link its three node pointers. The node
    // count and the leading field are zeroed last.
    m_contextValue = contextValue;

    SEETreeNode* head = AllocateAndInitializeTreeNode(&m_tree);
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
    ClearMapFreeValues(this);

    SEETreeNode* head = m_tree.head;
    void* eraseScratch = this;
    EraseTreeRange(&m_tree, &eraseScratch, &m_tree, head->left, &m_tree, head);

    CPoolAlloc<false>::Deallocate(m_tree.head, 48);
    m_tree.head = 0;
    m_tree.size = 0;
}
