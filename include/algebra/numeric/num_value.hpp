#pragma once
// ── Real + NumValue ───────────────────────────────────────────────────────────
// Real: alias for double-precision floating point.
// NumValue: a numeric leaf value — Int (int64), Rational (exact p/q), or
// Real (double). The numeric TYPE is a property of each Number leaf in an
// expression tree, not of the tree itself — a single tree may mix kinds
// (e.g. 1 + 3.14).
//
// Arithmetic promotes Int < Rational < Real:
//   Int + Real → Real,  Int/Int → Int when exact else Rational,  …
// Comparison is kind-agnostic (2 == 2/1 == 2.0).
// Split out of numeric.hpp.

#include <algebra/numeric/rational_number.hpp>

#include <cmath>
#include <cstdint>
#include <cstdio>   // snprintf only: to_string's decimal form, no stream deps
#include <limits>
#include <string>
// No stream dependency at all: the numeric headers carry no operator<< and
// never touch <iostream>/<ostream>. Text formatting lives where a stream is
// already at hand (detail::expr::num_key / print_num build the print form;
// the frontend prints through Expr::print). Bare-target rule: see
// TODO_TAMANHO_ESP32.md and check_ownership.sh §5.
#include <optional>
#include <stdexcept>
#include <utility>

namespace algebra {

using Real = double;

struct NumValue;

// Complex builder (free function: the constructors need it before the class
// is complete, and it needs the class to be complete). A part that is itself
// complex or poison poisons the whole value — nesting is not a thing here:
// a part is a scalar (Int/Rational/Real).
auto make_complex(const NumValue& re, const NumValue& im) -> NumValue;

struct NumValue {
    // `RealValue`, not `Real`: `algebra::Real` is the public double alias a few
    // lines above, and an enumerator with the same spelling shadowed it — 334
    // `-Wshadow` warnings from one declaration, which is why the flag was off.
    // ComplexValue is the numeric-level complex (plan level A): it arises
    // from N()/evaluation (sqrt(-4) -> 2i), never from the parser. The
    // components are doubles — exact rational complex numbers (1/2 + 3/4 i)
    // are a level-B feature (tree leaves), see TODO_COMPLEXOS.md.
    enum class Kind { Int, Rational, RealValue, ComplexValue };

    // One component of a ComplexValue: a SCALAR NumValue (Int/Rational/Real —
    // an Int component normalizes into the Rational on storage; Int is exact
    // as Rational with denominator 1). Stored flat, not as nested NumValues:
    // a class cannot contain a member of its own type. This Complex is the
    // algebra's own two-part number (Re, Im) — it has nothing to do with
    // std::complex, and both parts keep their exact kind: 1/2 + 3/4 i stays
    // exact Rational, and only N()/Real inputs make a part approximate.
    struct Part {
        Rational q{};      // the exact component when exact
        double   d = 0.0;  // the Real component when !exact
        bool     exact = true;
        bool     bad   = false;
    };

    Kind         kind = Kind::Int;
    std::int64_t i    = 0;
    Rational     q;
    double       d    = 0.0;
    Part         re_part{};   // read only when kind == ComplexValue
    Part         im_part{};   // read only when kind == ComplexValue
    bool         bad  = false;   // poison: an operation overflowed or hit /0

    NumValue() = default;
    NumValue(int v)            : kind{Kind::Int}, i{v} {}
    NumValue(std::int64_t v)   : kind{Kind::Int}, i{v} {}
    NumValue(Rational v)       : kind{Kind::Rational}, q{v}, bad{!v.ok()} {}
    NumValue(double v)         : kind{Kind::RealValue}, d{v} {}
    // Complex constructors are defined below (they need make_complex).

    // A poison value: the no-exceptions stand-in for an evaluation/overflow
    // error. Callers that care test ok(); comparisons with it are false and
    // arithmetic through it stays poison.
    [[nodiscard]] static auto invalid() -> NumValue { NumValue v; v.bad = true; return v; }

    // Complex from two scalar parts. A part that is itself complex or poison
    // poisons the whole value (nesting is not a thing here — a part is a
    // scalar: Int/Rational/Real).
    NumValue(NumValue re, NumValue im) {
        *this = make_complex(re, im);
    }
    NumValue(double re, double im) {
        *this = make_complex(NumValue{re}, NumValue{im});
    }

    [[nodiscard]] auto is_int() const      -> bool { return kind == Kind::Int; }
    [[nodiscard]] auto is_rational() const -> bool { return kind == Kind::Rational; }
    [[nodiscard]] auto is_real() const     -> bool { return kind == Kind::RealValue; }
    [[nodiscard]] auto is_complex() const  -> bool { return kind == Kind::ComplexValue; }
    // Exact means Int/Rational. A Real leaf is approximate; a complex leaf is
    // approximate in both components (level A) — both gate the exact tiers.
    [[nodiscard]] auto is_exact() const    -> bool {
        return kind == Kind::Int || kind == Kind::Rational;
    }

    // Valid iff no operation overflowed or divided by zero. Poison is the
    // no-exceptions stand-in for the overflow/division faults that used to throw.
    [[nodiscard]] auto ok() const -> bool { return !bad; }

    // The exact integer value when the value is integral (Int: always;
    // Rational: denominator 1; Real: integral double within int64 range).
    [[nodiscard]] auto as_int() const -> std::optional<std::int64_t> {
        switch (kind) {
            case Kind::Int:      return i;
            case Kind::Rational:
                return q.denominator() == 1
                    ? std::optional<std::int64_t>{q.numerator()}
                    : std::nullopt;
            case Kind::RealValue: {
                if (d != std::floor(d) || d <= -9.0e18 || d >= 9.0e18)
                    return std::nullopt;   // range-checked above: exact and in range
                return static_cast<std::int64_t>(d);   // NOLINT(bugprone-narrowing-conversions) range-checked above   // NOLINT(bugprone-narrowing-conversions)
            }
            case Kind::ComplexValue:
                return std::nullopt;   // a complex number is never an integer
        }
        return std::nullopt;
    }

    // NaN for a complex leaf: a complex number has no real value, and NaN is
    // the honest "no value" that compares false to everything (never a
    // silent 0). to_rational() poisons the same way.
    [[nodiscard]] auto to_real() const -> double {
        switch (kind) {
            case Kind::Int:      return static_cast<double>(i);
            case Kind::Rational: return static_cast<double>(q.numerator())
                                       / static_cast<double>(q.denominator());
            case Kind::RealValue:     return d;
            case Kind::ComplexValue:
                return std::numeric_limits<double>::quiet_NaN();
        }
        return 0.0;
    }

    // Promote-safe complex views: for mixed arithmetic (Int * Complex, etc.)
    // a SCALAR operand's complex view is (itself, 0) — reading re_value() on
    // a scalar would return the zero part, silently turning the operand into
    // 0. re_value()/im_value() below are only for kind == ComplexValue.
    [[nodiscard]] auto complex_re() const -> NumValue {
        return kind == Kind::ComplexValue ? re_value() : *this;
    }
    [[nodiscard]] auto complex_im() const -> NumValue {
        return kind == Kind::ComplexValue ? im_value()
                                          : NumValue{std::int64_t{0}};
    }

    // The scalar components of a ComplexValue, each back as a scalar NumValue
    // with its kind intact (an exact Rational part comes back as Rational).
    // Only valid when kind == ComplexValue.
    [[nodiscard]] auto re_value() const -> NumValue {
        if (re_part.bad) return invalid();
        return re_part.exact ? NumValue{re_part.q} : NumValue{re_part.d};
    }
    [[nodiscard]] auto im_value() const -> NumValue {
        if (im_part.bad) return invalid();
        return im_part.exact ? NumValue{im_part.q} : NumValue{im_part.d};
    }

    // Exact value only. A Real leaf has no exact rational form: with exceptions
    // disabled we return a poison Rational (denominator 0) instead of throwing.
    [[nodiscard]] auto to_rational() const -> Rational {
        if (kind == Kind::Int)      return Rational{i};
        if (kind == Kind::Rational) return q;
        return Rational{std::int64_t{1}, std::int64_t{0}};   // poison
    }

private:
    static auto promote(Kind a, Kind b) -> Kind {
        if (a == Kind::ComplexValue || b == Kind::ComplexValue) return Kind::ComplexValue;
        if (a == Kind::RealValue || b == Kind::RealValue) return Kind::RealValue;
        if (a == Kind::Rational || b == Kind::Rational) return Kind::Rational;
        return Kind::Int;
    }

    // ── Overflow-checked Int arithmetic helpers ────────────────────────────────
    // Every Int operation must detect an int64 overflow instead of wrapping
    // (wrapping would silently corrupt a mathematical result). Throws
    // std::overflow_error when the exact result leaves the int64 range.
    //
    // __int128 is a compiler extension (GCC/Clang, README: the project builds
    // with GCC 13+ / Clang 16+). It is used deliberately, so the pedantic
    // diagnostic is silenced for these three helpers rather than dropping
    // -Wpedantic from the whole build; a compiler without it gets the
    // equivalent compiler builtins.
#if defined(__SIZEOF_INT128__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
    static auto check_add(std::int64_t a, std::int64_t b) -> std::optional<std::int64_t> {
        const __int128 s = static_cast<__int128>(a) + b;
        if (s > std::numeric_limits<std::int64_t>::max()
            || s < std::numeric_limits<std::int64_t>::min())
            return std::nullopt;
        return static_cast<std::int64_t>(s);   // NOLINT(bugprone-narrowing-conversions) range-checked above
    }
    static auto check_sub(std::int64_t a, std::int64_t b) -> std::optional<std::int64_t> {
        const __int128 d = static_cast<__int128>(a) - b;
        if (d > std::numeric_limits<std::int64_t>::max()
            || d < std::numeric_limits<std::int64_t>::min())
            return std::nullopt;
        return static_cast<std::int64_t>(d);   // NOLINT(bugprone-narrowing-conversions) range-checked above
    }
    static auto check_mul(std::int64_t a, std::int64_t b) -> std::optional<std::int64_t> {
        const __int128 p = static_cast<__int128>(a) * b;
        if (p > std::numeric_limits<std::int64_t>::max()
            || p < std::numeric_limits<std::int64_t>::min())
            return std::nullopt;
        return static_cast<std::int64_t>(p);   // NOLINT(bugprone-narrowing-conversions) range-checked above
    }
#pragma GCC diagnostic pop
#else
    static auto check_add(std::int64_t a, std::int64_t b) -> std::optional<std::int64_t> {
        std::int64_t r = 0;
        if (__builtin_add_overflow(a, b, &r)) return std::nullopt;
        return r;
    }
    static auto check_sub(std::int64_t a, std::int64_t b) -> std::optional<std::int64_t> {
        std::int64_t r = 0;
        if (__builtin_sub_overflow(a, b, &r)) return std::nullopt;
        return r;
    }
    static auto check_mul(std::int64_t a, std::int64_t b) -> std::optional<std::int64_t> {
        std::int64_t r = 0;
        if (__builtin_mul_overflow(a, b, &r)) return std::nullopt;
        return r;
    }
#endif

public:
    // A poison operand makes every comparison a defined false (no throw).
    [[nodiscard]] friend auto operator==(const NumValue& a, const NumValue& b) -> bool {
        if (a.bad || b.bad) return false;
        // Kind-agnostic, exactly like the Real-vs-Rational rule below, and
        // component-wise: 2 == 2.0 == 2+0i; 1/2+3/4 i == 0.5+0.75 i (the part
        // comparison degrades Rational-vs-Real to doubles, as everywhere).
        // A NaN part makes the comparison false (never equal to itself).
        if (a.kind == Kind::ComplexValue || b.kind == Kind::ComplexValue)
            return a.complex_re() == b.complex_re() &&
                   a.complex_im() == b.complex_im();
        if (a.kind == Kind::RealValue || b.kind == Kind::RealValue)
            return a.to_real() == b.to_real();
        if (a.kind == Kind::Rational || b.kind == Kind::Rational)
            return a.to_rational() == b.to_rational();
        return a.i == b.i;
    }
    [[nodiscard]] friend auto operator!=(const NumValue& a, const NumValue& b) -> bool {
        return !(a == b);
    }
    [[nodiscard]] friend auto operator<(const NumValue& a, const NumValue& b) -> bool {
        if (a.bad || b.bad) return false;
        // Complex numbers are NOT ordered: every comparison with one is the
        // defined false (neither a<b nor b<a), never a silent garbage order.
        if (a.kind == Kind::ComplexValue || b.kind == Kind::ComplexValue)
            return false;
        if (a.kind == Kind::RealValue || b.kind == Kind::RealValue)
            return a.to_real() < b.to_real();
        if (a.kind == Kind::Rational || b.kind == Kind::Rational)
            return a.to_rational() < b.to_rational();
        return a.i < b.i;
    }
    [[nodiscard]] friend auto operator<=(const NumValue& a, const NumValue& b) -> bool {
        if (a.kind == Kind::ComplexValue || b.kind == Kind::ComplexValue) return false;
        return !(b < a);
    }
    [[nodiscard]] friend auto operator>(const NumValue& a, const NumValue& b) -> bool {
        return b < a;
    }
    [[nodiscard]] friend auto operator>=(const NumValue& a, const NumValue& b) -> bool {
        if (a.kind == Kind::ComplexValue || b.kind == Kind::ComplexValue) return false;
        return !(a < b);
    }

    [[nodiscard]] friend auto operator-(const NumValue& a) -> NumValue {
        if (a.bad) { NumValue r{std::int64_t{0}}; r.bad = true; return r; }
        switch (a.kind) {
            case Kind::Int:
                if (a.i == std::numeric_limits<std::int64_t>::min()) {
                    NumValue r{std::int64_t{0}}; r.bad = true; return r;
                }
                return NumValue{-a.i};
            case Kind::Rational: { NumValue r{NumValue{-a.q}}; r.bad = !r.q.ok(); return r; }
            case Kind::RealValue:     return NumValue{-a.d};
            case Kind::ComplexValue:
                return make_complex(-a.re_value(), -a.im_value());
        }
        return NumValue{std::int64_t{0}};
    }

    [[nodiscard]] friend auto operator+(NumValue a, NumValue b) -> NumValue {
        if (a.bad || b.bad) { NumValue r{std::int64_t{0}}; r.bad = true; return r; }
        switch (promote(a.kind, b.kind)) {
            case Kind::ComplexValue:
                return make_complex(a.complex_re() + b.complex_re(),
                                    a.complex_im() + b.complex_im());
            case Kind::RealValue:     return NumValue{a.to_real() + b.to_real()};
            case Kind::Rational: { NumValue r{a.to_rational() + b.to_rational()}; r.bad = !r.q.ok(); return r; }
            case Kind::Int: { auto s = check_add(a.i, b.i); if (!s) { NumValue r{std::int64_t{0}}; r.bad = true; return r; } return NumValue{*s}; }
        }
        return NumValue{std::int64_t{0}};
    }
    [[nodiscard]] friend auto operator-(NumValue a, NumValue b) -> NumValue {
        if (a.bad || b.bad) { NumValue r{std::int64_t{0}}; r.bad = true; return r; }
        switch (promote(a.kind, b.kind)) {
            case Kind::ComplexValue:
                return make_complex(a.complex_re() - b.complex_re(),
                                    a.complex_im() - b.complex_im());
            case Kind::RealValue:     return NumValue{a.to_real() - b.to_real()};
            case Kind::Rational: { NumValue r{a.to_rational() - b.to_rational()}; r.bad = !r.q.ok(); return r; }
            case Kind::Int: { auto s = check_sub(a.i, b.i); if (!s) { NumValue r{std::int64_t{0}}; r.bad = true; return r; } return NumValue{*s}; }
        }
        return NumValue{std::int64_t{0}};
    }
    [[nodiscard]] friend auto operator*(NumValue a, NumValue b) -> NumValue {
        if (a.bad || b.bad) { NumValue r{std::int64_t{0}}; r.bad = true; return r; }
        switch (promote(a.kind, b.kind)) {
            case Kind::ComplexValue:
                // (ar + ai i)(br + bi i) = (ar·br − ai·bi) + (ar·bi + ai·br) i
                return make_complex(
                    a.complex_re() * b.complex_re() - a.complex_im() * b.complex_im(),
                    a.complex_re() * b.complex_im() + a.complex_im() * b.complex_re());
            case Kind::RealValue:     return NumValue{a.to_real() * b.to_real()};
            case Kind::Rational: { NumValue r{a.to_rational() * b.to_rational()}; r.bad = !r.q.ok(); return r; }
            case Kind::Int: { auto s = check_mul(a.i, b.i); if (!s) { NumValue r{std::int64_t{0}}; r.bad = true; return r; } return NumValue{*s}; }
        }
        return NumValue{std::int64_t{0}};
    }
    friend auto operator+=(NumValue& a, NumValue b) -> NumValue& {
        a = a + b;
        return a;
    }
    // Division: Int/Int is exact — stays Int when it divides evenly,
    // otherwise promotes to Rational (no silent truncation).
    [[nodiscard]] friend auto operator/(NumValue a, NumValue b) -> NumValue {
        if (a.bad || b.bad || b == NumValue{std::int64_t{0}}) {
            NumValue r{std::int64_t{0}}; r.bad = true; return r;
        }
        switch (promote(a.kind, b.kind)) {
            case Kind::ComplexValue: {
                // b == 0 was poisoned by the guard above (== is component-wise).
                const NumValue c = b.complex_re(), dd = b.complex_im();
                if (dd == NumValue{std::int64_t{0}}) {
                    // Real divisor: component-wise. The general formula would
                    // square c — 1/(-2^50 + 0i) must not compute 2^100.
                    return make_complex(a.complex_re() / c, a.complex_im() / c);
                }
                const NumValue den = c * c + dd * dd;
                if (den == NumValue{std::int64_t{0}}) {
                    NumValue bad{std::int64_t{0}}; bad.bad = true; return bad;
                }
                return make_complex((a.complex_re() * c + a.complex_im() * dd) / den,
                                    (a.complex_im() * c - a.complex_re() * dd) / den);
            }
            case Kind::RealValue:     return NumValue{a.to_real() / b.to_real()};
            case Kind::Rational: { NumValue r{a.to_rational() / b.to_rational()}; r.bad = !r.q.ok(); return r; }
            case Kind::Int:
                // INT64_MIN / -1 overflows BEFORE the modulo can be evaluated
                // (x86 idiv faults on this case). Check first.
                if (a.i == std::numeric_limits<std::int64_t>::min() && b.i == -1) {
                    NumValue r{std::int64_t{0}}; r.bad = true; return r;
                }
                if (a.i % b.i == 0)
                    return NumValue{a.i / b.i};
                return NumValue{Rational{a.i, b.i}};
        }
        return NumValue{std::int64_t{0}};
    }

};

inline auto make_complex(const NumValue& re, const NumValue& im) -> NumValue {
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

// Text form of a numeric leaf — the core's only number->text path (no stream
// operators on the numeric types: the core never touches a terminal, and the
// frontend prints what this returns). Same text the removed operator<<
// produced: integral values of any kind as an integer, non-integral rationals
// as "p/q", reals in defaultfloat (%g, 6 significant digits).
[[nodiscard]] inline auto to_string(const NumValue& v) -> std::string {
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

} // namespace algebra
