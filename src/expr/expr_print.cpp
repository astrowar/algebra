// ── Definitions for <algebra/expr_print.hpp> (compiled once, not per TU)──────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <expr.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/expr/expr.hpp>
#include <algebra/expr/expr_print.hpp>

#include <limits>
#include <sstream>
#include <string>

namespace algebra::detail::expr {

auto num_key(const NumValue& v) -> std::string {
    // A complex leaf keys on its full text: to_real() is NaN for complex, and
    // every complex value would collapse onto "nan" — grouping distinct
    // constants as like terms.
    if (v.is_complex()) return to_string(v);
    // Explicit per-kind formatting (the numeric headers carry no stream
    // operators). Same text as the old `os << v`: integral values of any
    // kind print as their integer, non-integral rationals as p/q, reals as
    // the promoted double at max_digits10. int/rational go through std::to_string
    // (a plain buffer append); ostringstream stays only for the real path, where
    // the max_digits10 precision matters and the locale-independent round trip
    // through the stream is what the key has always produced.
    if (const auto iv = v.as_int())
        return std::to_string(*iv);
    if (v.is_rational()) {
        const Rational q = v.to_rational();
        return std::to_string(q.numerator()) + "/" + std::to_string(q.denominator());
    }
    std::ostringstream os;
    if (v.is_real())
        os.precision(std::numeric_limits<double>::max_digits10);
    os << v.to_real();
    return os.str();
}

// A Rational leaf is not an atom: `x^1/2` reparses as (x^1)/2 and `1/2^x` as
// 1/(2^x), so printing the value `1/2` glued together loses the tree (same
// family as R13 — the printer is part of the value contract). Emit it the way the
// parser builds it — `p / q`, a mul-precedence expression — and parenthesize it
// wherever a tighter operator would swallow part of it.
void print_num(std::ostringstream& os, const NumValue& v, int parent_prec) {
    if (v.is_complex()) { os << to_string(v); return; }    // level A: best-effort text
    if (auto iv = v.as_int()) { os << *iv; return; }        // integers, and x/1
    if (!v.is_exact()) { os << v.to_real(); return; }       // Real leaves as before
    const Rational q = v.to_rational();
    const bool need_parens = parent_prec > prec_mul;
    if (need_parens) os << '(';
    os << q.numerator() << " / " << q.denominator();
    if (need_parens) os << ')';
}

// print_into_impl moved to <src/expr/expr_print_walk.cpp>: the ITERATIVE
// walk (explicit task stack) keeps print depth off the C stack — see the
// P1 robustness item it closes. The numeric helpers above stay here.

}  // namespace algebra::detail::expr
