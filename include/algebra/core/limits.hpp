#pragma once
// ── Library-wide work limits (value-producing pipelines) ──────────────────────
// The equality engine already carries a per-request budget
// (EqualityOptions::limits → detail::equality::ResourceBudget). The
// *value-producing* pipelines (expand, simplify, factor, cancel, polynomial
// extraction, the parser) had no shared bound: `try_to_polynomial` treated
// `max_monomials == 0` as "unbounded", and `expand` distributed until the AST
// exploded. These constants give those pipelines one honest ceiling so that an
// untrusted input degrades to "not a polynomial" / "left unchanged" instead of
// hanging the thread or exhausting memory.
//
// Policy: exceeding a limit is never a mathematical claim. A bounded pipeline
// must preserve its input (or report failure), exactly like an exhausted
// equality tier returns Unknown.

#include <cstdint>

namespace algebra {

// CoefficientMap size ceiling used by `try_to_polynomial` when the caller asks
// for "unbounded" (0 / negative). Mirrors ResourceLimits::max_poly_monomials so
// the two layers agree on what "too big" means.
inline constexpr int kDefaultMaxMonomials = 4096;

// Total-degree ceiling for the same default path. Above it a polynomial is
// reported as "not extractable" rather than expanded.
inline constexpr std::int64_t kDefaultMaxPolyDegree = 4096;

// A named pair of polynomial ceilings.
//
// These two bounds used to be two positional `int`s at every call site, where
// `try_to_polynomial(e, out, 512, 4096)` is a perfectly plausible-looking typo
// that silently swaps monomials for degree (and `4096, 512` vs `512, 4096` both
// look "like limits"). A named type makes the transpose a type error and makes a
// call site readable. A non-positive field means "library default", never
// "unbounded".
struct PolyLimits {
    int monomials = kDefaultMaxMonomials;
    std::int64_t degree = kDefaultMaxPolyDegree;

    [[nodiscard]] static constexpr auto defaults() -> PolyLimits {
        return {kDefaultMaxMonomials, kDefaultMaxPolyDegree};
    }
    // The rational tier (try_to_rational_form) has always used a tighter degree
    // bound than raw extraction; this names that pair instead of writing 4096, 512.
    [[nodiscard]] static constexpr auto rational_tier() -> PolyLimits {
        return {kDefaultMaxMonomials, 512};
    }
    [[nodiscard]] constexpr auto normalized() const -> PolyLimits {
        return {monomials > 0 ? monomials : kDefaultMaxMonomials,
                degree > 0 ? degree : kDefaultMaxPolyDegree};
    }
};

// `expand()` is stricter than extraction: it also pays for the Add/Mul tree it
// builds and for the `simplify` pass that follows, so a Pow is only expanded
// through the polynomial backend when the result stays small.
inline constexpr int kMaxExpandMonomials = 1024;

// Distribution steps (Mul over Add/Sub) allowed in one `expand()` call. When
// exhausted, expansion stops where it is: the shape is left un-distributed.
inline constexpr std::int64_t kMaxExpandSteps = 100000;

// Coefficient-map size budget for the multivariate GCD (ISSUES.md R32).
// The fraction-field denominators and the content recursion swell on
// high-degree / high-variable input; once an intermediate working map crosses
// this many monomials the gcd degrades to the honest answer `1` at a *known*
// cost instead of paying for the whole expansion. It bounds the GCD's own
// working maps, not the inputs, so it is deliberately distinct from the
// extraction ceiling `kDefaultMaxMonomials`. (TODO_POLYNOMIAL.md §1b residual.)
inline constexpr int kMaxGcdWorkMonomials = 8192;

// Ceiling for a *recursive* pass: simplify / expand / canonicalize / factor /
// together / cancel / apart / horner / collect / replace / derivative walk the tree
// with one stack frame per level, so an input deeper than this is refused (input
// returned unchanged, or the refusal reported) instead of running the stack out.
// It is not a limit on expression size: a 20 000-term *sum* is a few levels deep and
// walks fine, while a 20 000-level left-nested chain is refused. Raise it together
// with the thread stack.
inline // Ceiling for the recursive passes (simplify/expand/canonicalize/…). Beyond it a
// public entry point refuses the input instead of recursing until the stack dies.
//
// It is deliberately build-dependent: a pass frame is ~2-3x larger under
// -fsanitize=address, and a tree that is comfortably inside the ceiling of an
// optimized build overflows the stack in a sanitizer build (measured: a 3000-node
// chain crashed in src/simplify/simplify.cpp under ASan while passing the 4096
// ceiling — ISSUES.md 2026-10-22 R16). A sanitizer build must therefore refuse
// earlier, not crash later.
// Re-measured 2026-12 after the complex-number Part fields grew NumValue
// (48B -> 112B): every frame carrying NumValue locals grew ~40%, and the
// sanitize boundary moved from ~450 to ~325 (binary search, macOS ASan;
// the full suite has less headroom than a scratch binary). 250 keeps a
// margin on both the scratch and the suite measurement, and on Linux CI
// (frames there are equal or smaller). The non-sanitize branch re-verified
// at 8192 without incident — 4096 keeps its margin.
// Portable sanitizer detection: clang does NOT define __SANITIZE_ADDRESS__
// (it uses __has_feature), so the old guard was dead code on clang — the
// ceiling stayed 4096 and the wide-tree test at ceiling/4 overflowed under
// ASan. Both checks are kept: __has_feature for clang, the macros for any
// toolchain that defines them.
// NOTE: the __has_feature probe must live in its own #if block. A single
// combined expression like `defined(__has_feature) && __has_feature(x)` does
// NOT work: the preprocessor substitutes every undefined identifier with 0
// *before* evaluating, so on GCC `__has_feature(x)` becomes `0(x)` and fails
// to parse ("missing binary operator before token") regardless of the
// short-circuiting `&&`.
#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__)
    // Toolchains that define these macros directly (GCC + -fsanitize=...).
#  define ALGEBRA_TRANSFORM_LOW_CEILING 1
#else
#  if defined(__has_feature)
    // Clang probes: must be probed here, in its own directive, or compilers
    // without __has_feature cannot even parse the expression (see above).
#    if __has_feature(address_sanitizer) || __has_feature(thread_sanitizer)
#      define ALGEBRA_TRANSFORM_LOW_CEILING 1
#    endif
#  endif
#endif

#if !defined(ALGEBRA_TRANSFORM_LOW_CEILING) && !defined(__OPTIMIZE__)
    // Unoptimised builds get the same low ceiling: with -O0 a recursion frame
    // can be several KB (no tail-merge, no register spilling discipline), so
    // depth 4096 overflows an 8 MiB stack — reachable in a plain no-build-type
    // configure, and right at the edge even optimised when argv/env shift the
    // stack base.
#  define ALGEBRA_TRANSFORM_LOW_CEILING 1
#endif

#ifdef ALGEBRA_TRANSFORM_LOW_CEILING
constexpr int kMaxTransformDepth = 250;
#else
constexpr int kMaxTransformDepth = 4096;
#endif

// Parser nesting ceiling. Each nesting level costs about five recursive frames
// (expr → term → unary → power → primary), so 2000 levels stay inside the
// default 8 MiB stack with a wide margin. Exceeding it is an *input* error and
// is reported as a parse error, like any other malformed input.
inline constexpr int kMaxParseDepth = 2000;

// Public helper depth() ceiling: the iterative walk itself is stack-safe, this
// only bounds the returned value for pathological inputs.
inline constexpr int kMaxReportedDepth = 1 << 20;

// Scratch para quem coleta as IDENTIDADES das variáveis de uma árvore (expr_free_symbols):
// um polinômio real tem pouquíssimas variáveis; 32 cobre qualquer caso legítimo e mantém o
// buffer na pilha do chamador. O retorno diz quantas existiam, então estourar o teto é
// visível ao chamador em vez de silencioso.
inline constexpr std::size_t kFreeSymbolScratch = 32;

}  // namespace algebra
