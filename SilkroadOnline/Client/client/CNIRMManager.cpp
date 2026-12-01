#include "CNIRMManager.h"

// Deferred callees, each resolved against coverage/sro_client.index.tsv. The symbol keeps the
// sub_<ADDR> linkage name used elsewhere in the repo; the comment records the resolved owner/role.
extern "C" void  __cdecl j__free(void* block);                      // 0xB42C7C lib:crt free

extern void  DestroyResourceEntryStrings(void* resource);           // 0x48ECD0 owner UNRESOLVED ('?') - frees the resource record's embedded strings
extern void  DestroyOuterHashStorage(void* container);              // 0x490060 lib:stl - destroys the outer hash container storage
extern void  DestroyInnerHashStorage(void* container);              // 0x48FF60 lib:stl - destroys an intermediate block's hash container storage
extern void* sub_402AE0(void* block, unsigned int nBytes);          // 0x402AE0 free - sized pooled deallocate
extern void  ThrowPointerListSubscriptError();                      // 0x490D00 lib:stl - list subscript bounds thrower
extern void  ThrowInnerListSubscriptError();                        // 0x490860 lib:stl
extern void  ThrowOuterListSubscriptError();                        // 0x490A90 lib:stl
extern void  sub_490EE0(void* a, void* b, void* c, unsigned d, void* e, unsigned f); // 0x490EE0 free - bucket range reseat helper
extern void  sub_491BA0();                                          // 0x491BA0 lib:stl - bucket bounds thrower
extern void  InsertNineInnerBucketIterators(void* dst, void* base, unsigned n);      // 0x4912A0 lib:stl
extern void  sub_491150(void* a, void* b, void* c, unsigned d, void* e, unsigned f); // 0x491150 free - bucket range reseat helper
extern void  sub_491C20();                                          // 0x491C20 lib:stl - bucket bounds thrower
extern void  InsertNineOuterBucketIterators(void* dst, void* base, unsigned n);      // 0x491550 lib:stl

// 0x48E8B0: free every owned resource record across the three nested container levels (manager hash ->
// intermediate block hash -> leaf pointer list -> resource record) and reset each level's list and
// bucket-vector state. The original passes `this` on the stack and returns it in EAX.
void* CNIRMManager::ClearOwnedResources()
{
    int self = (int)this;

    // Outer level: iterate the manager's hash list (head at this+0x0C, sentinel owner at this+0x08).
    DWORD* pOuterNode = **(DWORD***)(self + 12);
    int    outerListBase = self + 8;
    DWORD* pOuterIter = pOuterNode;
    while ( pOuterNode != *(DWORD**)(outerListBase + 4) )
    {
        int    blockWord = pOuterNode[9];
        DWORD* pMidNode = **(DWORD***)(blockWord + 8);
        DWORD* pMidListCtrl = (DWORD*)(blockWord + 4);
        DWORD* pBlock = (DWORD*)blockWord;
        DWORD* pMidIter = pMidNode;

        // Intermediate level: iterate the block's hash list.
        while ( pMidNode != (DWORD*)pMidListCtrl[1] )
        {
            int pLeaf = pMidNode[9];

            // Leaf level: free each resource record and its node.
            for ( DWORD* pLeafNode = **(DWORD***)(pLeaf + 4);
                  pLeafNode != *(DWORD**)(pLeaf + 4);
                  pLeafNode = (DWORD*)*pLeafNode )
            {
                void** pResource = (void**)pLeafNode[2];
                j__free(pResource[61]);                 // free the separately-owned pointer at resource+0xF4
                DestroyResourceEntryStrings(pResource);
                j__free(pResource);
                if ( pLeafNode == *(DWORD**)(pLeaf + 4) )
                    ThrowPointerListSubscriptError();
            }

            // Reset the leaf pointer-list and free its nodes (two identical passes, as emitted).
            DWORD** pLeafHeadSlot = *(DWORD***)(pLeaf + 4);
            DWORD*  pLeafChain = *pLeafHeadSlot;
            *pLeafHeadSlot = (DWORD*)pLeafHeadSlot;
            *(DWORD*)(*(DWORD*)(pLeaf + 4) + 4) = *(DWORD*)(pLeaf + 4);
            bool bLeafEmpty = pLeafChain == *(DWORD**)(pLeaf + 4);
            *(DWORD*)(pLeaf + 8) = 0;
            if ( !bLeafEmpty )
            {
                DWORD* pLeafFree;
                do
                {
                    pLeafFree = (DWORD*)*pLeafChain;
                    sub_402AE0(pLeafChain, 12);
                    pLeafChain = pLeafFree;
                }
                while ( pLeafFree != *(DWORD**)(pLeaf + 4) );
            }

            DWORD** pLeafHeadSlot2 = *(DWORD***)(pLeaf + 4);
            DWORD*  pLeafChain2 = *pLeafHeadSlot2;
            *pLeafHeadSlot2 = (DWORD*)pLeafHeadSlot2;
            *(DWORD*)(*(DWORD*)(pLeaf + 4) + 4) = *(DWORD*)(pLeaf + 4);
            bool bLeafEmpty2 = pLeafChain2 == *(DWORD**)(pLeaf + 4);
            *(DWORD*)(pLeaf + 8) = 0;
            if ( !bLeafEmpty2 )
            {
                DWORD* pLeafFree2;
                do
                {
                    pLeafFree2 = (DWORD*)*pLeafChain2;
                    sub_402AE0(pLeafChain2, 12);
                    pLeafChain2 = pLeafFree2;
                }
                while ( pLeafFree2 != *(DWORD**)(pLeaf + 4) );
            }

            sub_402AE0(*(void**)(pLeaf + 4), 12);
            *(DWORD*)(pLeaf + 4) = 0;
            j__free((void*)pLeaf);

            pMidListCtrl = pBlock + 1;
            if ( pMidIter == (DWORD*)pBlock[2] )
                ThrowInnerListSubscriptError();
            pMidIter = (DWORD*)*pMidIter;
            pMidNode = pMidIter;
        }

        // Reset the intermediate block's key-node list and free its 40-byte narrow-string key nodes.
        void** pMidKeySlot = (void**)pMidListCtrl[1];
        void*  pMidKeyNode = *pMidKeySlot;
        *pMidKeySlot = pMidKeySlot;
        *(DWORD*)(pMidListCtrl[1] + 4) = pMidListCtrl[1];
        bool bMidKeyEmpty = pMidKeyNode == (void*)pMidListCtrl[1];
        pMidListCtrl[2] = 0;
        if ( !bMidKeyEmpty )
        {
            void* pMidKeyNext;
            do
            {
                pMidKeyNext = *(void**)pMidKeyNode;
                unsigned int keyCap = *((DWORD*)pMidKeyNode + 8);        // narrow string capacity
                if ( keyCap >= 0x10 )
                    sub_402AE0(*((void**)pMidKeyNode + 3), keyCap + 1);
                *((DWORD*)pMidKeyNode + 8) = 15;
                *((DWORD*)pMidKeyNode + 7) = 0;
                *((BYTE*)pMidKeyNode + 12) = 0;
                sub_402AE0(pMidKeyNode, 40);
                pMidKeyNode = pMidKeyNext;
            }
            while ( pMidKeyNext != (void*)pMidListCtrl[1] );
        }

        // Reset the intermediate block's bucket vector, then destroy its hash storage and free it.
        unsigned int midCtrlA = pBlock[5];
        int savedEnd = pMidListCtrl[1];
        unsigned int midCtrlB = pBlock[6];
        DWORD* insertScratch = pMidListCtrl;
        DWORD  iterTriple[3];
        if ( midCtrlA > midCtrlB
          || (sub_490EE0(pBlock + 4, iterTriple, pBlock + 4, midCtrlA, pBlock + 4, midCtrlB),
              midCtrlA = pBlock[5], midCtrlA > pBlock[6]) )
            sub_491BA0();
        InsertNineInnerBucketIterators(&insertScratch, pBlock + 4, midCtrlA);
        pBlock[8] = 1;
        pBlock[9] = 1;
        DestroyInnerHashStorage(pBlock);
        j__free(pBlock);
        (void)savedEnd;

        outerListBase = self + 8;
        if ( pOuterIter == *(DWORD**)(self + 12) )
            ThrowOuterListSubscriptError();
        pOuterNode = (DWORD*)*pOuterIter;
        pOuterIter = (DWORD*)*pOuterIter;
    }

    // Reset the manager's own key-node list and free its 40-byte narrow-string key nodes.
    void** pManagerKeySlot = *(void***)(self + 12);
    void*  pManagerKeyNode = *pManagerKeySlot;
    *pManagerKeySlot = pManagerKeySlot;
    *(DWORD*)(*(DWORD*)(self + 12) + 4) = *(DWORD*)(self + 12);
    bool bManagerKeyEmpty = pManagerKeyNode == *(void**)(self + 12);
    *(DWORD*)(self + 16) = 0;
    if ( !bManagerKeyEmpty )
    {
        void* pManagerKeyNext;
        do
        {
            pManagerKeyNext = *(void**)pManagerKeyNode;
            unsigned int keyCap = *((DWORD*)pManagerKeyNode + 8);
            if ( keyCap >= 0x10 )
                sub_402AE0(*((void**)pManagerKeyNode + 3), keyCap + 1);
            *((DWORD*)pManagerKeyNode + 8) = 15;
            *((DWORD*)pManagerKeyNode + 7) = 0;
            *((BYTE*)pManagerKeyNode + 12) = 0;
            sub_402AE0(pManagerKeyNode, 40);
            pManagerKeyNode = pManagerKeyNext;
        }
        while ( pManagerKeyNext != *(void**)(self + 12) );
    }

    // Reset the manager's bucket vector.
    unsigned int mgrCtrlA = *(DWORD*)(self + 24);
    int savedManagerEnd = *(DWORD*)(self + 12);
    unsigned int mgrCtrlB = *(DWORD*)(self + 28);
    DWORD* insertScratch = (DWORD*)(self + 8);
    DWORD  iterTriple[3];
    iterTriple[0] = 0;
    if ( mgrCtrlA > mgrCtrlB
      || (iterTriple[0] = 0,
          sub_491150((void*)(self + 20), iterTriple, (void*)(self + 20), mgrCtrlA, (void*)(self + 20), mgrCtrlB),
          mgrCtrlA = *(DWORD*)(self + 24),
          iterTriple[0] = 0,
          *(DWORD*)(self + 24) > *(DWORD*)(self + 28)) )
    {
        sub_491C20();
    }
    InsertNineOuterBucketIterators(&insertScratch, (void*)(self + 20), mgrCtrlA);
    *(DWORD*)(self + 36) = 1;
    *(DWORD*)(self + 40) = 1;
    (void)savedManagerEnd;
    return this;
}

// 0x48E850: reset the vptr, tear down every owned resource, then destroy the outer hash container
// storage (at this+0x04). Returns this via the container-destroy tail call's EAX.
CNIRMManager::~CNIRMManager()
{
    // The compiler installs the CNIRMManager vftable (0xE19148) at entry, matching the original.
    ClearOwnedResources();
    DestroyOuterHashStorage((char*)this + 4);
}
