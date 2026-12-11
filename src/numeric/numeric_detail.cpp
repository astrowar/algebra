// ── Definitions for <algebra/numeric_detail.hpp> (compiled once, not per TU) ──
#include <algebra/core/text_sink.hpp>
#include <algebra/numeric/int128.hpp>
#include <algebra/numeric/int128_euclidean.hpp>
#include <algebra/numeric/num_value.hpp>
#include "numeric/numeric_detail.hpp"

#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <cstdio>

namespace algebra::detail::text {

// Same text `os.precision(max_digits10); os << d` produced — see the header for
// the equivalence check (250k values, zero divergences).
auto format_real(double d, int prec) -> std::string {
    char buf[64];
    const int n = std::snprintf(buf, sizeof(buf), "%.*g", prec, d);
    return std::string(buf, n > 0 ? static_cast<std::size_t>(n) : 0);
}

}  // namespace algebra::detail::text


namespace algebra::detail::numeric {

auto rational_gcd(const Rational& a, const Rational& b) -> Rational {
    const Int128 na = a.numerator();
    const Int128 da = a.denominator();
    const Int128 nb = b.numerator();
    const Int128 db = b.denominator();
    // gcd(|p1*q2|, |p2*q1|): abs and the remainder walk come from the shared
    // Euclidean algorithm (<algebra/core/euclidean.hpp>) specialised on Int128 —
    // one implementation of the policy that used to be re-written per kernel.
    Int128 x = na * db;
    if (x < 0) x = -x;
    Int128 y = nb * da;
    if (y < 0) y = -y;
    auto g = algebra::euclidean_gcd(x, y);
    const Int128 gx = g ? *g : Int128{0};
    const Int128 d = da * db;
    if (gx > std::numeric_limits<std::int64_t>::max()
        || d > std::numeric_limits<std::int64_t>::max())
        return Rational{1};
    return Rational{static_cast<std::int64_t>(gx), static_cast<std::int64_t>(d)};
}

}  // namespace algebra::detail::numeric

namespace algebra {
// Moved here from num_value.hpp on 2026-12-09 (inline-function audit:
// real bodies belong in TUs; header-inline copies multiply per call site).
auto make_complex(const NumValue& re, const NumValue& im) -> NumValue {
    NumValue r;
    r.kind = NumValue::Kind::ComplexValue;
    const auto fill = [](NumValue::Part& p, const NumValue& c) {
        if (c.bad || c.kind == NumValue::Kind::ComplexValue) { p.bad = true; return; }
        if (c.is_exact()) { p.exact = true; p.q = c.to_rational(); }   // Int normalizes to Rational
        else               { p.exact = false; p.d = c.to_real(); }
    };
    fill(r.re_part, re);
    fill(r.im_part, im);
    if (re.bad || im.bad ||
        re.kind == NumValue::Kind::ComplexValue ||
        im.kind == NumValue::Kind::ComplexValue)
        r.bad = true;
    return r;
}

[[nodiscard]] auto to_string(const NumValue& v) -> std::string {
    // Poison is the stand-in for an error — printing it as a number would
    // fabricate a value (it used to print "0").
    if (!v.ok()) return "poison";
    if (v.kind == NumValue::Kind::ComplexValue) {
        // "3 + 2i", "3 - 2i", "2" (zero imaginary), "i", "-i", and — because
        // the parts keep their kind — exact text for exact parts:
        // "3/4 + 1/2 i". Best-effort overall: the parser has no complex
        // literal (level A), so this form does not round-trip through parse().
        const NumValue re = v.re_value(), im = v.im_value();
        if (im == NumValue{std::int64_t{0}}) return to_string(re);
        if (re == NumValue{std::int64_t{0}}) {
            if (im == NumValue{std::int64_t{1}})  return "i";
            if (im == NumValue{std::int64_t{-1}}) return "-i";
            return to_string(im) + "i";
        }
        if (im < NumValue{std::int64_t{0}})
            return to_string(re) + " - " + to_string(-im) + "i";
        return to_string(re) + " + " + to_string(im) + "i";
    }
    if (const auto iv = v.as_int())
        return std::to_string(*iv);
    if (v.is_rational()) {
        const Rational q = v.to_rational();
        std::string s = std::to_string(q.numerator());
        if (q.denominator() != 1) {
            s += '/';
            s += std::to_string(q.denominator());
        }
        return s;
    }
    char buf[40];
    std::snprintf(buf, sizeof(buf), "%g", v.to_real());
    return buf;
}

}  // namespace algebra
