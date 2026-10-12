#include "malloc.h"
#include "../../unistd.h"

static Header base; // Empty list
static Header *freep = NULL;

/* needmore asks the kernel for more memory space.
 * @param size_t nunits: The required memory space.
 * @return A pointer to a header of the new memory block.
 */
Header *needmore(size_t nunits) {
  Header *up;

  if (nunits < MIN_ALLOC) {
    nunits = MIN_ALLOC;
  }

  up = (Header *)syscall_mmap(nunits * sizeof(Header));
  up->s.size = nunits;

  free((void *)(up + 1));
  return freep;

  return 0;
}

/* malloc: general purpose memory allocator.
 * @param nbytes: The required amount of memory space.
 * @return The address of the allocated memory.
 */
void *malloc(size_t nbytes) {
  Header *p;
  Header *prevp;
  size_t nunits;

  nunits = (nbytes + sizeof(Header) - 1) / sizeof(Header) + 1;

  prevp = freep;
  if (prevp == NULL) {
    // There's no list yet. So we create an empty one.
    base.s.ptr = freep = prevp = &base;
    base.s.size = 0;
  }

  // Search for the first-fit block
  for (p = prevp->s.ptr;; prevp = p, p = p->s.ptr) {
    if (p->s.size >= nunits) {
      // Found first-fit.

      if (p->s.size == nunits) {
        // Exact fit. We just update the previous block's pointer to the block
        // after this one.
        prevp->s.ptr = p->s.ptr;
      } else {
        // Bigger block. We use the end of the block and update the header's
        // size variable with the new (smaller) size.
        p->s.size -= nunits;
        // p = (Header *)((size_t)p + p->s.size); // This is wrong because we
        // want the size in blocks, not in bytes.
        p += p->s.size;
        p->s.size = nunits;
      }

      freep = prevp;
      return (void *)(p + 1);
    }

    if (p == freep) {
      // We checked the whole list and found no fit. We must ask the kernel for
      // more memory.
      p = needmore(nunits);

      if (p == NULL) {
        // No more memory left:
        return NULL;
      };
    }
  }
}

/* free: free a given memory address allocated by malloc.
 * It puts the block back on the list.
 * @param addr: The memory address.
 */
void free(void *addr) {
  Header *bp, *p;

  bp = (Header *)addr - 1; // The header of the block.

  for (p = freep; !(bp > p && bp < p->s.ptr); p = p->s.ptr) {
    if (p >= p->s.ptr && (bp > p || bp < p->s.ptr)) {
      // Frees a block at the start or at the end.
      break;
    }
  }

  if (bp + bp->s.size == p->s.ptr) {
    // Join to the next block.
    bp->s.size += p->s.ptr->s.size;
    bp->s.ptr = p->s.ptr->s.ptr;
  } else {
    bp->s.ptr = p->s.ptr;
  }

  if (p + p->s.size == bp) {
    // Join to the previous block.
    p->s.size += bp->s.size;
    p->s.ptr = bp->s.ptr;
  } else {
    p->s.ptr = bp;
  }

  freep = p;
}
