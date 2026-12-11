// ── Definitions for <algebra/numeric_detail.hpp> (compiled once, not per TU) ──
#include <algebra/core/text_sink.hpp>
#include <algebra/numeric/int128.hpp>
#include <algebra/numeric/int128_euclidean.hpp>
#include <algebra/numeric/num_value.hpp>
#include "core/numeric/numeric_detail.hpp"

#include <cstdint>
#include <cstdio>
#include <limits>
#include <optional>

namespace algebra::detail::text {

// Same text `os.precision(max_digits10); os << d` produced — see the header for
// the equivalence check (250k values, zero divergences). snprintf-style buffer
// write: NUL-terminated when cap > 0, returns the char count excluding it.
auto format_real(double d, int prec, char* out, std::size_t cap) -> std::size_t {
    // Measure first (the C99 null-buffer probe), then render into the caller's
    // storage. Two passes keep the truncation contract exact without a manual
    // width walk; formatting is off every hot path that matters.
    const int need = std::snprintf(nullptr, 0, "%.*g", prec, d);
    if (need <= 0) return 0;
    if (out != nullptr && cap > 0)
        std::snprintf(out, cap, "%.*g", prec, d);   // writes at most cap-1 chars + NUL
    return static_cast<std::size_t>(need);
}

auto format_real(double d, char* out, std::size_t cap) -> std::size_t {
    return format_real(d, static_cast<int>(std::numeric_limits<double>::max_digits10),
                       out, cap);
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

[[nodiscard]] auto to_string(const NumValue& v, char* out, std::size_t cap) -> std::size_t {
    // Render-into-caller-storage writer (no std::string anywhere in this TU's
    // number->text path): each append counts what WOULD be written even past
    // the buffer end, so the return value stays an exact length while `out`
    // only ever receives cap-1 chars plus the NUL.
    struct Out { char* buf; std::size_t cap; std::size_t n = 0; };
    const auto put_len = [](Out& o, const char* s, std::size_t k) {
        for (std::size_t i = 0; i < k; ++i) { if (o.n + 1 < o.cap) o.buf[o.n] = s[i]; ++o.n; }
    };
    const auto put = [&put_len](Out& o, const char* lit) {
        std::size_t k = 0; while (lit[k]) ++k; put_len(o, lit, k);
    };
    const auto put_int = [&put_len](Out& o, std::int64_t val) {
        char t[24];
        const int k = std::snprintf(t, sizeof t, "%lld", static_cast<long long>(val));
        if (k > 0) put_len(o, t, static_cast<std::size_t>(k));
    };
    const auto put_real = [&put_len](Out& o, double d) {
        char t[48];
        const int k = std::snprintf(t, sizeof t, "%g", d);
        if (k > 0) put_len(o, t, static_cast<std::size_t>(k));
    };

    // Poison is the stand-in for an error — printing it as a number would
    // fabricate a value (it used to print "0").
    const auto render = [&]<class Self>(Self&& self, const NumValue& value, Out& o) -> void {
        if (!value.ok()) { put(o, "poison"); return; }
        if (value.is_complex()) {
            // "3 + 2i", "3 - 2i", "2" (zero imaginary), "i", "-i", and — because
            // the parts keep their kind — exact text for exact parts:
            // "3/4 + 1/2 i". Best-effort overall: the parser has no complex
            // literal (level A), so this form does not round-trip through parse().
            const NumValue re = value.re_value(), im = value.im_value();
            if (im == NumValue{std::int64_t{0}}) { self(self, re, o); return; }
            if (re == NumValue{std::int64_t{0}}) {
                if (im == NumValue{std::int64_t{1}})  { put(o, "i"); return; }
                if (im == NumValue{std::int64_t{-1}}) { put(o, "-i"); return; }
                self(self, im, o); put(o, "i"); return;
            }
            if (im < NumValue{std::int64_t{0}}) {
                self(self, re, o); put(o, " - "); self(self, -im, o); put(o, "i"); return;
            }
            self(self, re, o); put(o, " + "); self(self, im, o); put(o, "i"); return;
        }
        if (const auto iv = value.as_int()) { put_int(o, *iv); return; }
        if (value.is_rational()) {
            const Rational q = value.to_rational();
            put_int(o, q.numerator());
            if (q.denominator() != 1) { put(o, "/"); put_int(o, q.denominator()); }
            return;
        }
        put_real(o, value.to_real());
    };

    Out o{out, cap};
    render(render, v, o);
    if (out != nullptr && cap > 0)
        out[o.n < cap ? o.n : cap - 1] = '\0';
    return o.n;
}

}  // namespace algebra
