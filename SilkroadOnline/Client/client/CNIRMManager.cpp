#include "CNIRMManager.h"
#include "BSLib/PoolAlloc.h"   // CPoolAlloc<false>::Deallocate (the unlocked pool, 0x402AE0)

// Deferred callees, each resolved against coverage/sro_client.index.tsv. The symbol keeps the
// sub_<ADDR> linkage name used elsewhere in the repo; the comment records the resolved owner/role.
extern "C" void  __cdecl j__free(void* block);                      // 0xB42C7C lib:crt free

extern void  DestroyResourceEntryStrings(void* resource);           // 0x48ECD0 owner UNRESOLVED ('?') - frees the resource record's embedded strings
extern void  DestroyOuterHashStorage(void* container);              // 0x490060 lib:stl - destroys the outer hash container storage
extern void  DestroyInnerHashStorage(void* container);              // 0x48FF60 lib:stl - destroys an intermediate block's hash container storage
extern void  ThrowPointerListSubscriptError();                      // 0x490D00 lib:stl - list subscript bounds thrower
extern void  ThrowInnerListSubscriptError();                        // 0x490860 lib:stl
extern void  ThrowOuterListSubscriptError();                        // 0x490A90 lib:stl
extern void  EraseVectorRange8A(void* a, void* b, void* c, unsigned d, void* e, unsigned f); // 0x490EE0 free - erase a bucket-vector range (inner block)
extern void  sub_491BA0();                                          // 0x491BA0 lib:stl - bucket-vector bounds thrower (no index name)
extern void  InsertNineInnerBucketIterators(void* dst, void* base, unsigned n);      // 0x4912A0 lib:stl
extern void  EraseVectorRange8B(void* a, void* b, void* c, unsigned d, void* e, unsigned f); // 0x491150 free - erase a bucket-vector range (manager level)
extern void  sub_491C20();                                          // 0x491C20 lib:stl - bucket bounds thrower
extern void  InsertNineOuterBucketIterators(void* dst, void* base, unsigned n);      // 0x491550 lib:stl

// Reset one level's circular element list and free its 40-byte nodes (each owns its narrow-string key).
// Written inline per call site below to keep the emitted code byte-exact; this comment documents the shape.

// 0x48E8B0: free every owned resource record across the three nested container levels (manager hash ->
// intermediate block hash -> leaf pointer list -> resource record) and reset each level's list and
// bucket-vector state. The original passes `this` on the stack and returns it in EAX.
void* CNIRMManager::ClearOwnedResources()
{
    // Outer level: walk the manager hash's element list; each element's value is an intermediate block.
    SNIRMHashNode* pOuterNode = m_hash.listEnd->next;
    SNIRMHashNode* pOuterIter = pOuterNode;
    while ( pOuterNode != m_hash.listEnd )
    {
        SNIRMBlock*    pBlock   = (SNIRMBlock*)pOuterNode->value;
        SNIRMHashNode* pMidNode = pBlock->hash.listEnd->next;
        SNIRMHashNode* pMidIter = pMidNode;

        // Intermediate level: walk the block hash's element list; each element's value is a leaf holder.
        while ( pMidNode != pBlock->hash.listEnd )
        {
            SNIRMLeafList* pLeaf = (SNIRMLeafList*)pMidNode->value;

            // Leaf level: free each resource record and its node.
            for ( SNIRMLeafNode* pLeafNode = pLeaf->sentinel->next;
                  pLeafNode != pLeaf->sentinel;
                  pLeafNode = pLeafNode->next )
            {
                SNIRMResRecord* pResource = pLeafNode->record;
                j__free(pResource->ownedPtr);               // free the separately-owned pointer at resource+0xF4
                DestroyResourceEntryStrings(pResource);
                j__free(pResource);
                if ( pLeafNode == pLeaf->sentinel )
                    ThrowPointerListSubscriptError();
            }

            // Reset the leaf circular list and free its 12-byte nodes (two identical passes, as emitted).
            SNIRMLeafNode* pLeafChain = pLeaf->sentinel->next;
            pLeaf->sentinel->next = pLeaf->sentinel;
            pLeaf->sentinel->prev = pLeaf->sentinel;
            bool bLeafEmpty = pLeafChain == pLeaf->sentinel;
            pLeaf->count = 0;
            if ( !bLeafEmpty )
            {
                SNIRMLeafNode* pLeafFree;
                do
                {
                    pLeafFree = pLeafChain->next;
                    CPoolAlloc<false>::Deallocate(pLeafChain, 12);
                    pLeafChain = pLeafFree;
                }
                while ( pLeafFree != pLeaf->sentinel );
            }

            SNIRMLeafNode* pLeafChain2 = pLeaf->sentinel->next;
            pLeaf->sentinel->next = pLeaf->sentinel;
            pLeaf->sentinel->prev = pLeaf->sentinel;
            bool bLeafEmpty2 = pLeafChain2 == pLeaf->sentinel;
            pLeaf->count = 0;
            if ( !bLeafEmpty2 )
            {
                SNIRMLeafNode* pLeafFree2;
                do
                {
                    pLeafFree2 = pLeafChain2->next;
                    CPoolAlloc<false>::Deallocate(pLeafChain2, 12);
                    pLeafChain2 = pLeafFree2;
                }
                while ( pLeafFree2 != pLeaf->sentinel );
            }

            CPoolAlloc<false>::Deallocate(pLeaf->sentinel, 12);
            pLeaf->sentinel = 0;
            j__free(pLeaf);

            if ( pMidIter == pBlock->hash.listEnd )
                ThrowInnerListSubscriptError();
            pMidIter = pMidIter->next;
            pMidNode = pMidIter;
        }

        // Reset the block hash's element list and free its 40-byte key/element nodes.
        SNIRMHashNode* pMidKeyNode = pBlock->hash.listEnd->next;
        pBlock->hash.listEnd->next = pBlock->hash.listEnd;
        pBlock->hash.listEnd->prev = pBlock->hash.listEnd;
        bool bMidKeyEmpty = pMidKeyNode == pBlock->hash.listEnd;
        pBlock->hash.count = 0;
        if ( !bMidKeyEmpty )
        {
            SNIRMHashNode* pMidKeyNext;
            do
            {
                pMidKeyNext = pMidKeyNode->next;
                if ( pMidKeyNode->keyCap >= 0x10 )
                    CPoolAlloc<false>::Deallocate(*(void**)pMidKeyNode->keyBuf, pMidKeyNode->keyCap + 1);
                pMidKeyNode->keyCap = 15;
                pMidKeyNode->keyLen = 0;
                pMidKeyNode->keyBuf[0] = 0;
                CPoolAlloc<false>::Deallocate(pMidKeyNode, 40);
                pMidKeyNode = pMidKeyNext;
            }
            while ( pMidKeyNext != pBlock->hash.listEnd );
        }

        // Reset the block hash's bucket vector, then destroy its hash storage and free the block.
        unsigned int midBucketSize = pBlock->hash.bucketSize;
        unsigned int midBucketCap  = pBlock->hash.bucketCap;
        DWORD* insertScratch = (DWORD*)&pBlock->hash.listCtrl;
        DWORD  iterTriple[3];
        if ( midBucketSize > midBucketCap
          || (EraseVectorRange8A(&pBlock->hash.bucketPrefix, iterTriple, &pBlock->hash.bucketPrefix, midBucketSize,
                         &pBlock->hash.bucketPrefix, midBucketCap),
              midBucketSize = pBlock->hash.bucketSize, midBucketSize > pBlock->hash.bucketCap) )
            sub_491BA0();
        InsertNineInnerBucketIterators(&insertScratch, &pBlock->hash.bucketPrefix, midBucketSize);
        pBlock->hash.flagA = 1;
        pBlock->hash.flagB = 1;
        DestroyInnerHashStorage(pBlock);
        j__free(pBlock);

        if ( pOuterIter == m_hash.listEnd )
            ThrowOuterListSubscriptError();
        pOuterNode = pOuterIter->next;
        pOuterIter = pOuterIter->next;
    }

    // Reset the manager hash's element list and free its 40-byte key/element nodes.
    SNIRMHashNode* pManagerKeyNode = m_hash.listEnd->next;
    m_hash.listEnd->next = m_hash.listEnd;
    m_hash.listEnd->prev = m_hash.listEnd;
    bool bManagerKeyEmpty = pManagerKeyNode == m_hash.listEnd;
    m_hash.count = 0;
    if ( !bManagerKeyEmpty )
    {
        SNIRMHashNode* pManagerKeyNext;
        do
        {
            pManagerKeyNext = pManagerKeyNode->next;
            if ( pManagerKeyNode->keyCap >= 0x10 )
                CPoolAlloc<false>::Deallocate(*(void**)pManagerKeyNode->keyBuf, pManagerKeyNode->keyCap + 1);
            pManagerKeyNode->keyCap = 15;
            pManagerKeyNode->keyLen = 0;
            pManagerKeyNode->keyBuf[0] = 0;
            CPoolAlloc<false>::Deallocate(pManagerKeyNode, 40);
            pManagerKeyNode = pManagerKeyNext;
        }
        while ( pManagerKeyNext != m_hash.listEnd );
    }

    // Reset the manager hash's bucket vector.
    unsigned int mgrBucketSize = m_hash.bucketSize;
    unsigned int mgrBucketCap  = m_hash.bucketCap;
    DWORD* insertScratch = (DWORD*)&m_hash.listCtrl;
    DWORD  iterTriple[3];
    iterTriple[0] = 0;
    if ( mgrBucketSize > mgrBucketCap
      || (iterTriple[0] = 0,
          EraseVectorRange8B(&m_hash.bucketPrefix, iterTriple, &m_hash.bucketPrefix, mgrBucketSize,
                     &m_hash.bucketPrefix, mgrBucketCap),
          mgrBucketSize = m_hash.bucketSize,
          iterTriple[0] = 0,
          m_hash.bucketSize > m_hash.bucketCap) )
    {
        sub_491C20();
    }
    InsertNineOuterBucketIterators(&insertScratch, &m_hash.bucketPrefix, mgrBucketSize);
    m_hash.flagA = 1;
    m_hash.flagB = 1;
    return this;
}

// 0x48E850: reset the vptr, tear down every owned resource, then destroy the outer hash container
// storage (at this+0x04). Returns this via the container-destroy tail call's EAX.
CNIRMManager::~CNIRMManager()
{
    // The compiler installs the CNIRMManager vftable (0xE19148) at entry, matching the original.
    ClearOwnedResources();
    DestroyOuterHashStorage(&m_hash);
}
