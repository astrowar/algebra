// ── Definitions for <algebra/expr_print.hpp> (compiled once, not per TU)──────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <expr.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/core/text_sink.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/expr/expr_print.hpp>

#include <limits>
#include <string>

namespace algebra::detail::expr {

auto num_key(const NumValue& v) -> std::string {
    // A complex leaf keys on its full text: to_real() is NaN for complex, and
    // every complex value would collapse onto "nan" — grouping distinct
    // constants as like terms. The numeric module renders into a caller buffer;
    // the frontend boundary is where std::string is born.
    if (v.is_complex()) {
        char buf[96];
        const std::size_t n = to_string(v, buf, sizeof buf);
        return std::string(buf, n < sizeof buf ? n : sizeof buf - 1);
    }
    // Explicit per-kind formatting: integral values of any kind print as their
    // integer, non-integral rationals as p/q, reals as the promoted double at
    // max_digits10. Every branch is a plain append (text::Sink / format_real);
    // the real path keeps the exact text the stream used to produce — see
    // detail::text::format_real for the equivalence check.
    if (const auto iv = v.as_int())
        return std::to_string(*iv);
    if (v.is_rational()) {
        const Rational q = v.to_rational();
        return std::to_string(q.numerator()) + "/" + std::to_string(q.denominator());
    }
    char buf[48];
    const std::size_t n = text::format_real(v.to_real(), buf, sizeof buf);
    return std::string(buf, n < sizeof buf ? n : sizeof buf - 1);
}

// A Rational leaf is not an atom: `x^1/2` reparses as (x^1)/2 and `1/2^x` as
// 1/(2^x), so printing the value `1/2` glued together loses the tree (same
// family as R13 — the printer is part of the value contract). Emit it the way the
// parser builds it — `p / q`, a mul-precedence expression — and parenthesize it
// wherever a tighter operator would swallow part of it.
void print_num(text::Sink& os, const NumValue& v, int parent_prec) {
    if (v.is_complex()) {
        char buf[96];                              // level A: best-effort text
        const std::size_t n = to_string(v, buf, sizeof buf);
        (void)n;  // NUL-terminated buffer is the contract; length not needed here
        os.put(buf);                              // NUL-terminated; put stops there
        return;
    }
    if (auto iv = v.as_int()) { os.put_int(*iv); return; }   // integers, and x/1
    if (!v.is_exact()) {
        char buf[48];
        const std::size_t n = text::format_real(v.to_real(), buf, sizeof buf);
        (void)n;
        os.put(buf);
        return;
    }
    const Rational q = v.to_rational();
    const bool need_parens = parent_prec > prec_mul;
    if (need_parens) os.put("(");
    os.put_int(q.numerator());
    os.put(" / ");
    os.put_int(q.denominator());
    if (need_parens) os.put(")");
}

// print_into_impl moved to <src/expr/expr_print_walk.cpp>: the ITERATIVE
// walk (explicit task stack) keeps print depth off the C stack — see the
// P1 robustness item it closes. The numeric helpers above stay here.

}  // namespace algebra::detail::expr
