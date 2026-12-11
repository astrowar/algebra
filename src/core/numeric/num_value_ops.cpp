// ── Definitions for <algebra/numeric/num_value.hpp> — the NumValue operators ────────
// WHY THIS FILE EXISTS (measured, 2026-12-11): these operators were defined INLINE
// inside the class, so every TU that touched arithmetic emitted its own copy.
// tools/code_by_module.py counted them in a Release build:
//
//     bytes/copy  copies  modules   symbol
//          4.1 KB      20         8   operator-(NumValue, NumValue)
//          3.1 KB      19         7   operator*(NumValue, NumValue)
//          5.4 KB      13         6   operator/(NumValue, NumValue)
//          2.6 KB      21         7   operator+(NumValue, NumValue)
//                                 ─────────────────────────────────
//                            513 KB of redundant bodies across the archive
//
// The linker keeps ONE copy (COMDAT), but the archive pays for all of them and every
// consumer's link time does too; worse, each caller drags the WHOLE body with it —
// Int, Rational, Real AND Complex paths together — which is why `evaluate_impl` shows
// up as the single largest function in the linked binary. Declaring in the header and
// defining ONCE collapses N instantiations into one body: the same mechanism this repo
// already proved with core/key_list.hpp (its Impl lives only in src/core/key_list.cpp).
//
// The bodies below are VERBATIM moves — no semantics changed, only where they live.
// Friendship applies to an out-of-line definition too, so the private `promote()` stays
// reachable exactly as before (it is the one name that needs qualifying here).
#include <algebra/numeric/num_value.hpp>

#include <cstdint>
#include <limits>

namespace algebra {

[[nodiscard]] auto operator==(const NumValue& a, const NumValue& b) -> bool {

        if (a.bad || b.bad) return false;
        // Kind-agnostic, exactly like the Real-vs-Rational rule below, and
        // component-wise: 2 == 2.0 == 2+0i; 1/2+3/4 i == 0.5+0.75 i (the part
        // comparison degrades Rational-vs-Real to doubles, as everywhere).
        // A NaN part makes the comparison false (never equal to itself).
        if (a.kind == NumValue::Kind::ComplexValue || b.kind == NumValue::Kind::ComplexValue)
            return a.complex_re() == b.complex_re() &&
                   a.complex_im() == b.complex_im();
        if (a.kind == NumValue::Kind::RealValue || b.kind == NumValue::Kind::RealValue)
            return a.to_real() == b.to_real();
        if (a.kind == NumValue::Kind::Rational || b.kind == NumValue::Kind::Rational)
            return a.to_rational() == b.to_rational();
        return a.i == b.i;
}

[[nodiscard]] auto operator!=(const NumValue& a, const NumValue& b) -> bool {

        return !(a == b);
}

[[nodiscard]] auto operator<(const NumValue& a, const NumValue& b) -> bool {

        if (a.bad || b.bad) return false;
        // Complex numbers are NOT ordered: every comparison with one is the
        // defined false (neither a<b nor b<a), never a silent garbage order.
        if (a.kind == NumValue::Kind::ComplexValue || b.kind == NumValue::Kind::ComplexValue)
            return false;
        if (a.kind == NumValue::Kind::RealValue || b.kind == NumValue::Kind::RealValue)
            return a.to_real() < b.to_real();
        if (a.kind == NumValue::Kind::Rational || b.kind == NumValue::Kind::Rational)
            return a.to_rational() < b.to_rational();
        return a.i < b.i;
}

[[nodiscard]] auto operator<=(const NumValue& a, const NumValue& b) -> bool {

        if (a.kind == NumValue::Kind::ComplexValue || b.kind == NumValue::Kind::ComplexValue) return false;
        return !(b < a);
}

[[nodiscard]] auto operator>(const NumValue& a, const NumValue& b) -> bool {

        return b < a;
}

[[nodiscard]] auto operator>=(const NumValue& a, const NumValue& b) -> bool {

        if (a.kind == NumValue::Kind::ComplexValue || b.kind == NumValue::Kind::ComplexValue) return false;
        return !(a < b);
}

[[nodiscard]] auto operator-(const NumValue& a) -> NumValue {

        if (a.bad) { NumValue r{std::int64_t{0}}; r.bad = true; return r; }
        switch (a.kind) {
            case NumValue::Kind::Int:
                if (a.i == std::numeric_limits<std::int64_t>::min()) {
                    NumValue r{std::int64_t{0}}; r.bad = true; return r;
                }
                return NumValue{-a.i};
            case NumValue::Kind::Rational: { NumValue r{NumValue{-a.q}}; r.bad = !r.q.ok(); return r; }
            case NumValue::Kind::RealValue:     return NumValue{-a.d};
            case NumValue::Kind::ComplexValue:
                return make_complex(-a.re_value(), -a.im_value());
        }
        ALGEBRA_UNREACHABLE();         // exhaustive over promote()'s four results
}

[[nodiscard]] auto operator+(NumValue a, NumValue b) -> NumValue {

        if (a.bad || b.bad) { NumValue r{std::int64_t{0}}; r.bad = true; return r; }
        switch (NumValue::promote(a.kind, b.kind)) {
            case NumValue::Kind::ComplexValue:
                return make_complex(a.complex_re() + b.complex_re(),
                                    a.complex_im() + b.complex_im());
            case NumValue::Kind::RealValue:     return NumValue{a.to_real() + b.to_real()};
            case NumValue::Kind::Rational: { NumValue r{a.to_rational() + b.to_rational()}; r.bad = !r.q.ok(); return r; }
            case NumValue::Kind::Int: { auto s = NumValue::check_add(a.i, b.i); if (!s) { NumValue r{std::int64_t{0}}; r.bad = true; return r; } return NumValue{*s}; }
        }
        ALGEBRA_UNREACHABLE();         // exhaustive over promote()'s four results
}

[[nodiscard]] auto operator-(NumValue a, NumValue b) -> NumValue {

        if (a.bad || b.bad) { NumValue r{std::int64_t{0}}; r.bad = true; return r; }
        switch (NumValue::promote(a.kind, b.kind)) {
            case NumValue::Kind::ComplexValue:
                return make_complex(a.complex_re() - b.complex_re(),
                                    a.complex_im() - b.complex_im());
            case NumValue::Kind::RealValue:     return NumValue{a.to_real() - b.to_real()};
            case NumValue::Kind::Rational: { NumValue r{a.to_rational() - b.to_rational()}; r.bad = !r.q.ok(); return r; }
            case NumValue::Kind::Int: { auto s = NumValue::check_sub(a.i, b.i); if (!s) { NumValue r{std::int64_t{0}}; r.bad = true; return r; } return NumValue{*s}; }
        }
        ALGEBRA_UNREACHABLE();         // exhaustive over promote()'s four results
}

[[nodiscard]] auto operator*(NumValue a, NumValue b) -> NumValue {

        if (a.bad || b.bad) { NumValue r{std::int64_t{0}}; r.bad = true; return r; }
        switch (NumValue::promote(a.kind, b.kind)) {
            case NumValue::Kind::ComplexValue:
                // (ar + ai i)(br + bi i) = (arÂ·br âˆ’ aiÂ·bi) + (arÂ·bi + aiÂ·br) i
                return make_complex(
                    a.complex_re() * b.complex_re() - a.complex_im() * b.complex_im(),
                    a.complex_re() * b.complex_im() + a.complex_im() * b.complex_re());
            case NumValue::Kind::RealValue:     return NumValue{a.to_real() * b.to_real()};
            case NumValue::Kind::Rational: { NumValue r{a.to_rational() * b.to_rational()}; r.bad = !r.q.ok(); return r; }
            case NumValue::Kind::Int: { auto s = NumValue::check_mul(a.i, b.i); if (!s) { NumValue r{std::int64_t{0}}; r.bad = true; return r; } return NumValue{*s}; }
        }
        ALGEBRA_UNREACHABLE();         // exhaustive over promote()'s four results
}

auto operator+=(NumValue& a, NumValue b) -> NumValue& {

        a = a + b;
        return a;
}

[[nodiscard]] auto operator/(NumValue a, NumValue b) -> NumValue {

        if (a.bad || b.bad || b == NumValue{std::int64_t{0}}) {
            NumValue r{std::int64_t{0}}; r.bad = true; return r;
        }
        switch (NumValue::promote(a.kind, b.kind)) {
            case NumValue::Kind::ComplexValue: {
                // b == 0 was poisoned by the guard above (== is component-wise).
                const NumValue c = b.complex_re(), dd = b.complex_im();
                if (dd == NumValue{std::int64_t{0}}) {
                    // Real divisor: component-wise. The general formula would
                    // square c â€” 1/(-2^50 + 0i) must not compute 2^100.
                    return make_complex(a.complex_re() / c, a.complex_im() / c);
                }
                // No den==0 guard needed: dd != 0 was established above (the
                // real-divisor branch took the zero-im case), so c^2+dd^2 cannot
                // vanish; an overflowing product comes back POISON, which compares
                // false against everything and stays poison through the quotient.
                const NumValue den = c * c + dd * dd;
                return make_complex((a.complex_re() * c + a.complex_im() * dd) / den,
                                    (a.complex_im() * c - a.complex_re() * dd) / den);
            }
            case NumValue::Kind::RealValue:     return NumValue{a.to_real() / b.to_real()};
            case NumValue::Kind::Rational: { NumValue r{a.to_rational() / b.to_rational()}; r.bad = !r.q.ok(); return r; }
            case NumValue::Kind::Int:
                // INT64_MIN / -1 overflows BEFORE the modulo can be evaluated
                // (x86 idiv faults on this case). Check first.
                if (a.i == std::numeric_limits<std::int64_t>::min() && b.i == -1) {
                    NumValue r{std::int64_t{0}}; r.bad = true; return r;
                }
                if (a.i % b.i == 0)
                    return NumValue{a.i / b.i};
                return NumValue{Rational{a.i, b.i}};
        }
        ALGEBRA_UNREACHABLE();         // exhaustive over promote()'s four results
}

}  // namespace algebra
