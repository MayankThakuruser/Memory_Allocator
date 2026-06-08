/*
 * ============================================================
 * SUGGESTIONS FOR IMPROVEMENT
 * ============================================================
 *
 * 1. FREE FUNCTION: There's no my_free(). Add one that marks a block
 *    is_free = true and then coalesces adjacent free blocks by walking
 *    the linked list (merge neighbors to fight fragmentation).
 *
 * 2. FIRST-FIT vs BEST-FIT: The current search uses first-fit (takes
 *    the first block large enough). Consider best-fit (smallest block
 *    that still fits) to reduce wasted space, or next-fit (resume scan
 *    from last position) for speed.
 *
 * 3. ALIGNMENT: Returned pointers aren't guaranteed to be aligned to
 *    alignof(max_align_t). Add padding so every allocation starts on an
 *    8- or 16-byte boundary; misaligned access is UB on some archs and
 *    slow everywhere.
 *
 * 4. THREAD SAFETY: No locking. If used from multiple threads, protect
 *    the free-list walk with a mutex or switch to a lock-free structure.
 *
 * 5. GROW THE HEAP: Right now the slab is fixed at 256 bytes. When
 *    my_malloc() finds no suitable block, call mmap() again to grab a
 *    new slab and link it in, rather than returning nullptr.
 *
 * 6. HEADER SIZE / METADATA OVERHEAD: sizeof(Header) is 24 bytes on
 *    most 64-bit systems (size_t + bool + padding + pointer). For small
 *    allocations this is crushing. Pack the struct or store size+flags
 *    in a single word (use the low bits of the pointer for flags).
 *
 * 7. CANARY / GUARD VALUES: Write a magic number at the end of each
 *    block and check it on free to catch buffer overflows early.
 * ============================================================
 */

#include <iostream>
#include <sys/mman.h>
using namespace std;

struct Header {
    size_t size;    // usable bytes after this header (does NOT include sizeof(Header))
    bool   is_free;
    Header* next;  // pointer to the next header in the free list
};

void print_heap(Header* head) {
    int block_num = 1;
    // FIX 4: Walk the linked list instead of doing raw pointer arithmetic.
    // Raw arithmetic is fragile if blocks are ever non-contiguous.
    while (head != nullptr) {
        cout << "Block " << block_num
             << " — size: " << head->size
             << ", free: "  << head->is_free
             << endl;
        head = head->next;
        block_num++;
    }
}

void* my_malloc(Header* head, size_t size) {
    // FIX 1: Walk the entire linked list instead of only checking base.
    // Previously the function returned immediately from the first block
    // regardless of whether later free blocks existed.
    Header* h = head;
    while (h != nullptr) {
        if (h->is_free && h->size >= size) {

            // FIX 2: Only split when there is enough room for a new Header
            // AND at least 1 usable byte behind it. Without this guard,
            // the new header would be written past the end of the block,
            // corrupting adjacent memory.
            const size_t min_split = sizeof(Header) + 1;
            if (h->size >= size + min_split) {
                // Carve a new free block out of the tail of this block.
                Header* split = (Header*)((char*)h + sizeof(Header) + size);
                split->size    = h->size - size - sizeof(Header);
                split->is_free = true; // FIX 6: use true/false, not 1/0, to match bool type
                // FIX 3: Maintain the linked list across the split.
                // Previously h->next was never updated, leaving the list broken.
                split->next    = h->next;
                h->next        = split;
            }
            // If there isn't room to split, hand out the whole block
            // (internal fragmentation, but avoids a corrupt mini-header).

            h->size    = size; // update only when we actually split; optional otherwise
            h->is_free = false;
            return (char*)h + sizeof(Header);
        }
        h = h->next;
    }
    return nullptr; // no suitable block found
}

int main() {
    void* slab = mmap(nullptr, 256, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (slab == MAP_FAILED) {
        cout << "mmap failed" << endl;
        return 1;
    }

    char*   base = (char*)slab;
    Header* h    = (Header*)base;
    h->size    = 256 - sizeof(Header);
    h->is_free = true;
    h->next    = nullptr;

    cout << "Before malloc:" << endl;
    print_heap(h);

    void* ptr = my_malloc(h, 50);
    cout << "\nAfter malloc 50 bytes (ptr=" << ptr << "):" << endl;
    print_heap(h);

    void* ptr2 = my_malloc(h, 30);
    cout << "\nAfter malloc 30 bytes (ptr2=" << ptr2 << "):" << endl;
    print_heap(h);

    munmap(slab, 256); // FIX 5: removed stray double-semicolons (cosmetic)
    return 0;
}
