// ── Static pool allocator ─────────────────────────────────────────────────────
// Serves every operator new/delete in the linked program from one fixed-size
// static buffer, giving a device build a hard, bounded, known RAM footprint.
//
// Design (free-list allocator):
//   * the arena is a single free block at startup;
//   * the FREE LIST is kept sorted by block address; a free block's first two
//     words are {size, next-free}, a used block's first two words are its size.
//     Because the list is address-ordered, a freed block's physical neighbours
//     (when free) are exactly its list predecessor and successor, so coalescing
//     is two local adjacency checks — no cross-block size bookkeeping;
//   * allocation is first-fit; a leftover that can hold another block is split
//     off and re-listed;
//   * every block is a multiple of the alignment unit and the arena is aligned,
//     so every payload is aligned for std::max_align_t with no per-alloc
//     padding arithmetic.
//
// Difference from a heap-backed reference: the arena is a fixed static array
// sized by ALGEBRA_POOL_SIZE, so RAM is bounded by construction and there is no
// growth path. A request no free block can satisfy fails cleanly (overflow →
// null); in the no-exceptions device build a caller that exhausts the pool sees
// null and degrades gracefully instead of corrupting memory.
//
// The library has two function-local `static` heap objects (the parser's
// default variable-name set and the integration kernel table) that live for the
// whole program. Because this is a reusing allocator (never a wipe-reset), those
// blocks are simply kept; algebra_pool_reset() only re-baselines the statistics.
//
// Compiled into the library only when ALGEBRA_POOL_ALLOC is defined (CMake
// option ALGEBRA_POOL_ALLOC). Default builds leave this file out and keep
// glibc's malloc, so the ordinary desktop test suite is untouched.

#include <algebra/memory/pool_alloc.hpp>

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <new>

namespace {

using std::size_t;

#ifndef ALGEBRA_POOL_SIZE
#define ALGEBRA_POOL_SIZE (384u * 1024u)
#endif

constexpr size_t ALIGN = alignof(std::max_align_t);   // 16 (64-bit) / 8 (32-bit)
constexpr size_t HDR   = 2 * sizeof(void*);            // committed header words

// One 16-byte header sits at the head of every block. For a free block it is a
// free-list node {size, next}; for a used block it stores {size, (unused)}.
struct Block { size_t size; Block* next; };

alignas(ALIGN) char arena[ALGEBRA_POOL_SIZE];

Block* head = nullptr;      // free list, kept sorted by block address
bool   usable = false;

size_t live = 0, peak = 0, total = 0, overflows = 0, nalloc = 0;

inline size_t roundup(size_t n) { return (n + ALIGN - 1) & ~(size_t)(ALIGN - 1); }

void pool_init() {
    if (usable) return;
    size_t capacity = ALGEBRA_POOL_SIZE & ~(size_t)(ALIGN - 1); // fix: round down to avoid buffer overflow
    if (capacity < 2 * HDR + ALIGN) return;   // arena too small
    Block* b = reinterpret_cast<Block*>(arena);
    b->size = capacity;   // whole arena, one block (size incl. header)
    b->next = nullptr;
    head = b;
    usable = true;
    live = peak = total = overflows = nalloc = 0;
}

void* algebra_alloc(size_t n) {
    if (n == 0) n = 1;
    if (!usable) pool_init();
    if (!usable) { ++overflows; return nullptr; }
    
    size_t need = roundup(n) + HDR;   // payload (aligned) + committed header
    Block** link = &head;
    Block* cur = head;
    
    while (cur) {
        if (cur->size >= need) {
            // Split off a free remainder if it can hold another block.
            if (cur->size >= need + HDR + ALIGN) {
                size_t keep = need;
                Block* rest = reinterpret_cast<Block*>(reinterpret_cast<char*>(cur) + keep);
                rest->size = cur->size - keep;
                rest->next = cur->next;
                *link = rest; // Rest replaces cur in the free list
                cur->size = keep;
            } else {
                *link = cur->next; // Just detach cur
            }
            cur->next = nullptr;
            live  += cur->size; // fix: use exact block size for accurate accounting
            total += cur->size;
            if (live > peak) peak = live;
            ++nalloc;
            return reinterpret_cast<char*>(cur) + HDR;
        }
        link = &cur->next;
        cur = cur->next;
    }
    ++overflows;
    return nullptr;
}

void algebra_dealloc(void* p) {
    if (!p) return;
    Block* b = reinterpret_cast<Block*>(reinterpret_cast<char*>(p) - HDR);
    
    // Basic safety against rogue pointers
    if (reinterpret_cast<char*>(b) < arena || reinterpret_cast<char*>(b) >= arena + ALGEBRA_POOL_SIZE) {
        return;
    }
    
    size_t sz = b->size;
    Block** link = &head;
    Block* prev = nullptr;
    
    while (*link && size_t(*link) < size_t(b)) {
        prev = *link;
        link = &(*link)->next;
    }
    
    // Double free check
    if (*link == b) return;
    
    b->next = *link;
    *link = b;
    
    // Coalesce with physical successor
    if (b->next && reinterpret_cast<char*>(b) + b->size == reinterpret_cast<char*>(b->next)) {
        b->size += b->next->size;
        b->next = b->next->next;
    }
    
    // Coalesce with physical predecessor
    if (prev && reinterpret_cast<char*>(prev) + prev->size == reinterpret_cast<char*>(b)) {
        prev->size += b->size;
        prev->next = b->next;
    }
    
    if (sz <= live) live -= sz;
    else live = 0; // Fix underflow
}

}  // namespace

// ── global operator new/delete overrides (compiled only in a pool build) ─────

void* operator new(size_t n) {
    void* p = algebra_alloc(n);
    if (!p) {
#ifdef __cpp_exceptions
        throw std::bad_alloc();
#else
        std::abort();
#endif
    }
    return p;
}

void* operator new[](size_t n) {
    void* p = algebra_alloc(n);
    if (!p) {
#ifdef __cpp_exceptions
        throw std::bad_alloc();
#else
        std::abort();
#endif
    }
    return p;
}

void* operator new(size_t n, const std::nothrow_t&) noexcept { return algebra_alloc(n); }
void* operator new[](size_t n, const std::nothrow_t&) noexcept { return algebra_alloc(n); }

void  operator delete(void* p) noexcept       { algebra_dealloc(p); }
void  operator delete[](void* p) noexcept      { algebra_dealloc(p); }
void  operator delete(void* p, size_t) noexcept      { algebra_dealloc(p); }
void  operator delete[](void* p, size_t) noexcept   { algebra_dealloc(p); }

namespace algebra {

// First call performs the real init (one big free block). Later calls are a
// *soft* reset: the free list is kept (destructors already returned
// per-command memory to it, and long-lived statics still own their blocks), so
// no live memory is wiped — only the statistics are re-baselined.
void algebra_pool_reset() {
    if (!usable) pool_init();
    peak = live;
    total = overflows = nalloc = 0;
}
long long algebra_peak_heap()      { return static_cast<long long>(peak); }
long long algebra_heap_used()      { return static_cast<long long>(live); }
long long algebra_heap_allocated() { return static_cast<long long>(total); }
long long algebra_heap_overflow()  { return static_cast<long long>(overflows); }
long long algebra_alloc_count()    { return static_cast<long long>(nalloc); }

// Validate the free list: address-ordered, in-bounds, non-overlapping, with
// well-formed sizes. Returns true when the arena is a clean partition.
bool algebra_pool_verify() {
    if (!usable) return false;
    size_t prev = 0;
    size_t capacity = ALGEBRA_POOL_SIZE & ~(size_t)(ALIGN - 1);
    for (Block* b = head; b; b = b->next) {
        size_t a = size_t(b) - size_t(arena);
        if (a < prev || a >= capacity || a + b->size > capacity
            || b->size < HDR || (b->size & (ALIGN - 1)))
            return false;
        if (b->next && a + b->size > size_t(b->next) - size_t(arena))
            return false;   // this free block overlaps the next
        prev = a;
    }
    return true;
}

}  // namespace algebra
