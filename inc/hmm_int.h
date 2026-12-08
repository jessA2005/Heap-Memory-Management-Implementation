/*
 * File : hmm_int.h
 * Desc : Int. block metadata, const, and freelist helpers for HMM
 */

#ifndef HMM_INTERNAL_H
#define HMM_INTERNAL_H

#include <stddef.h>
#include <stdint.h>



/* 16-byte alignment */
#define ALIGNMENT         16UL
#define ALIGN(size)       (((size) + (ALIGNMENT - 1UL)) & ~(ALIGNMENT - 1UL))

/* Batch sbrk() calls in 128 KB chunks to minimize syscall overhead */
#define SBRK_CHUNK_SIZE   (128UL * 1024UL)
#define SHRINK_THRESHOLD  (128UL * 1024UL)
#define MIN_SPLIT_PAYLOAD 16UL


/*i put uppder bound for heap memory requested size*/
#define HMM_MAX_REQ ((size_t)INTPTR_MAX - sizeof(block_header_t) - SBRK_CHUNK_SIZE - ALIGNMENT)



/* Padded to 32 bytes (a multiple of 16) so payload pointers stay 16-byte aligned */
typedef struct block_header {
    size_t size;                    // Payload size in bytes (excluding header)
    size_t is_free;                 // 1 = free, 0 = allocated   
    struct block_header *phys_prev; // Physically adjacent block lower in memory 
    size_t _pad;                    // Explicit padding to 32 bytes 
} block_header_t;



void hmm_split_block(block_header_t *block, size_t req_size);


typedef struct free_node {
	struct block_header *prev;
	struct block_header *next;	

} free_node_t;

/* Shared heap state def. in HmmAlloc.c */
extern block_header_t *hmm_free_list_head;
extern block_header_t *hmm_last_block;
extern void *hmm_heap_start;
extern void *hmm_heap_end;
extern void *hmm_raw_heap_start;



static inline int hmm_check_align(size_t size, size_t *out_aligned) {
if(size > HMM_MAX_REQ) return -1;
*out_aligned = (size == 0)? ALIGNMENT: ALIGN(size);
return 0;	

}

static inline free_node_t *hmm_free_node(block_header_t *block)
{
return (free_node_t*)(block+1);
}

static inline void hmm_freelist_insert(block_header_t *block)
{

    free_node_t *node = hmm_free_node(block);
    node->prev = NULL;
    node->next = hmm_free_list_head;
    if (hmm_free_list_head != NULL) {
        hmm_free_node(hmm_free_list_head)->prev = block;
    }
    hmm_free_list_head = block;
}

static inline void hmm_freelist_remove(block_header_t *block)
{

    free_node_t *node = hmm_free_node(block);
    if (node->prev != NULL) {
        hmm_free_node(node->prev)->next = node->next;
    } else {
        hmm_free_list_head = node->next;
    }
    if (node->next != NULL) {
        hmm_free_node(node->next)->prev = node->prev;
    }
    node->prev = NULL;
    node->next = NULL;
}

static inline block_header_t *hmm_next_phys(block_header_t *block)
{
    char *next_addr = (char *)(block + 1) + block->size;
    if ((void *)next_addr >= hmm_heap_end) {
        return NULL;
    }
    return (block_header_t *)next_addr;
}

#endif /* HMM_INTERNAL_H */
