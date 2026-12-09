// ── Static pool allocator ─────────────────────────────────────────────────────
// Serves operator new/delete from one fixed-size static buffer (ALGEBRA_POOL_SIZE),
// giving a device build a hard, bounded RAM footprint. Free list is address-sorted
// with O(1) in-place splits and coalescing of physical neighbours.
#include <algebra/memory/pool_alloc.hpp>

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <new>

// Host builds spill to malloc when the arena is exhausted, so enabling the pool
// never changes the observable failure mode: bad_alloc still means "the system
// cannot give memory", not "the arena filled up". Embedded builds keep the hard
// bounded-RAM contract (ALGEBRA_POOL_STRICT=1, set by CMake): no spill,
// overflow is a real failure — that is the whole point of the arena there.
#ifndef ALGEBRA_POOL_STRICT
#define ALGEBRA_POOL_STRICT 0
#endif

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

// The free list is global mutable state and the suite legitimately runs worker
// threads that allocate concurrently (equality_adversarial_bg / _robustness spawn
// std::thread and hit operator new from them). Every list operation therefore
// takes this lock.
// Construction trap that cost a hang: `static std::mutex* m = new std::mutex()`
// routes its `new` through OUR operator new override -> algebra_alloc -> tries
// to lock this same not-yet-constructed mutex -> self-deadlock on the first
// allocation ever. Placement-new into static storage with call_once allocates
// nothing, is thread-safe, and never registers a destructor (late CRT frees
// after static destruction stay harmless).
inline std::mutex& pool_mutex() {
    alignas(std::mutex) static unsigned char storage[sizeof(std::mutex)];
    static std::once_flag once;
    std::call_once(once, [] { new (storage) std::mutex(); });
    return *reinterpret_cast<std::mutex*>(storage);
}

inline size_t roundup(size_t n) { return (n + ALIGN - 1) & ~(size_t)(ALIGN - 1); }

// NOTE: callers hold pool_mutex (algebra_alloc / reset) — never lock here,
// the non-recursive mutex would self-deadlock.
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
    std::lock_guard<std::mutex> guard(pool_mutex());   // caller-visible entry: take it here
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
        // Not ours: a block handed out by the malloc fallback (host builds).
        // Silently dropping it here would leak every spilled allocation.
        // Outside the lock: CRT free never touches the list.
        if constexpr (!ALGEBRA_POOL_STRICT) std::free(p);
        return;
    }

    std::lock_guard<std::mutex> guard(pool_mutex());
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

namespace {
[[nodiscard]] void* pool_or_spill(size_t n) {
    void* p = algebra_alloc(n);
    if (p) return p;
    if constexpr (ALGEBRA_POOL_STRICT) {
#ifdef __cpp_exceptions
        throw std::bad_alloc();
#else
        std::abort();
#endif
    }
    return std::malloc(n ? n : 1);
}
}  // namespace

void* operator new(size_t n) { return pool_or_spill(n); }

void* operator new[](size_t n) { return pool_or_spill(n); }

void* operator new(size_t n, const std::nothrow_t&) noexcept {
    void* p = algebra_alloc(n);
    if (p) return p;
    if constexpr (ALGEBRA_POOL_STRICT) return nullptr;
    return std::malloc(n ? n : 1);
}
void* operator new[](size_t n, const std::nothrow_t&) noexcept {
    void* p = algebra_alloc(n);
    if (p) return p;
    if constexpr (ALGEBRA_POOL_STRICT) return nullptr;
    return std::malloc(n ? n : 1);
}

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
    std::lock_guard<std::mutex> guard(pool_mutex());
    if (!usable) pool_init();
    peak = live;
    total = overflows = nalloc = 0;
}
long long algebra_peak_heap()      { std::lock_guard<std::mutex> g(pool_mutex()); return static_cast<long long>(peak); }
long long algebra_heap_used()      { std::lock_guard<std::mutex> g(pool_mutex()); return static_cast<long long>(live); }
long long algebra_heap_allocated() { std::lock_guard<std::mutex> g(pool_mutex()); return static_cast<long long>(total); }
long long algebra_heap_overflow()  { std::lock_guard<std::mutex> g(pool_mutex()); return static_cast<long long>(overflows); }
long long algebra_alloc_count()    { std::lock_guard<std::mutex> g(pool_mutex()); return static_cast<long long>(nalloc); }

// Validate the free list: address-ordered, in-bounds, non-overlapping, with
// well-formed sizes. Returns true when the arena is a clean partition.
bool algebra_pool_verify() {
    std::lock_guard<std::mutex> guard(pool_mutex());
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
