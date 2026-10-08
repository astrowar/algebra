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

#include <algebra/rational_number.hpp>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <utility>

namespace algebra {

using Real = double;

struct NumValue {
    enum class Kind { Int, Rational, Real };

    Kind         kind = Kind::Int;
    std::int64_t i    = 0;
    Rational     q;
    double       d    = 0.0;

    NumValue() = default;
    NumValue(int v)            : kind{Kind::Int}, i{v} {}
    NumValue(std::int64_t v)   : kind{Kind::Int}, i{v} {}
    NumValue(Rational v)       : kind{Kind::Rational}, q{v} {}
    NumValue(double v)         : kind{Kind::Real}, d{v} {}

    [[nodiscard]] auto is_int() const      -> bool { return kind == Kind::Int; }
    [[nodiscard]] auto is_rational() const -> bool { return kind == Kind::Rational; }
    [[nodiscard]] auto is_real() const     -> bool { return kind == Kind::Real; }
    [[nodiscard]] auto is_exact() const    -> bool { return kind != Kind::Real; }

    // The exact integer value when the value is integral (Int: always;
    // Rational: denominator 1; Real: integral double within int64 range).
    [[nodiscard]] auto as_int() const -> std::optional<std::int64_t> {
        switch (kind) {
            case Kind::Int:      return i;
            case Kind::Rational:
                return q.denominator() == 1
                    ? std::optional<std::int64_t>{q.numerator()}
                    : std::nullopt;
            case Kind::Real: {
                if (d != std::floor(d) || d <= -9.0e18 || d >= 9.0e18)
                    return std::nullopt;
                return static_cast<std::int64_t>(d);
            }
        }
        return std::nullopt;
    }

    [[nodiscard]] auto to_real() const -> double {
        switch (kind) {
            case Kind::Int:      return static_cast<double>(i);
            case Kind::Rational: return static_cast<double>(q.numerator())
                                       / static_cast<double>(q.denominator());
            case Kind::Real:     return d;
        }
        return 0.0;
    }

    // Exact value only — throws for Real leaves.
    [[nodiscard]] auto to_rational() const -> Rational {
        if (kind == Kind::Int)      return Rational{i};
        if (kind == Kind::Rational) return q;
        throw std::runtime_error{"NumValue::to_rational: not an exact value"};
    }

private:
    static auto promote(Kind a, Kind b) -> Kind {
        if (a == Kind::Real || b == Kind::Real) return Kind::Real;
        if (a == Kind::Rational || b == Kind::Rational) return Kind::Rational;
        return Kind::Int;
    }

public:
    [[nodiscard]] friend auto operator==(const NumValue& a, const NumValue& b) -> bool {
        if (a.kind == Kind::Real || b.kind == Kind::Real)
            return a.to_real() == b.to_real();
        if (a.kind == Kind::Rational || b.kind == Kind::Rational)
            return a.to_rational() == b.to_rational();
        return a.i == b.i;
    }
    [[nodiscard]] friend auto operator!=(const NumValue& a, const NumValue& b) -> bool {
        return !(a == b);
    }
    [[nodiscard]] friend auto operator<(const NumValue& a, const NumValue& b) -> bool {
        if (a.kind == Kind::Real || b.kind == Kind::Real)
            return a.to_real() < b.to_real();
        if (a.kind == Kind::Rational || b.kind == Kind::Rational)
            return a.to_rational() < b.to_rational();
        return a.i < b.i;
    }
    [[nodiscard]] friend auto operator<=(const NumValue& a, const NumValue& b) -> bool {
        return !(b < a);
    }
    [[nodiscard]] friend auto operator>(const NumValue& a, const NumValue& b) -> bool {
        return b < a;
    }
    [[nodiscard]] friend auto operator>=(const NumValue& a, const NumValue& b) -> bool {
        return !(b < a);
    }

    [[nodiscard]] friend auto operator-(const NumValue& a) -> NumValue {
        switch (a.kind) {
            case Kind::Int:      return NumValue{-a.i};
            case Kind::Rational: return NumValue{-a.q};
            case Kind::Real:     return NumValue{-a.d};
        }
        return NumValue{std::int64_t{0}};
    }

    [[nodiscard]] friend auto operator+(NumValue a, NumValue b) -> NumValue {
        switch (promote(a.kind, b.kind)) {
            case Kind::Real:     return NumValue{a.to_real() + b.to_real()};
            case Kind::Rational: return NumValue{a.to_rational() + b.to_rational()};
            case Kind::Int:      return NumValue{a.i + b.i};
        }
        return NumValue{std::int64_t{0}};
    }
    [[nodiscard]] friend auto operator-(NumValue a, NumValue b) -> NumValue {
        switch (promote(a.kind, b.kind)) {
            case Kind::Real:     return NumValue{a.to_real() - b.to_real()};
            case Kind::Rational: return NumValue{a.to_rational() - b.to_rational()};
            case Kind::Int:      return NumValue{a.i - b.i};
        }
        return NumValue{std::int64_t{0}};
    }
    [[nodiscard]] friend auto operator*(NumValue a, NumValue b) -> NumValue {
        switch (promote(a.kind, b.kind)) {
            case Kind::Real:     return NumValue{a.to_real() * b.to_real()};
            case Kind::Rational: return NumValue{a.to_rational() * b.to_rational()};
            case Kind::Int:      return NumValue{a.i * b.i};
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
        if (b == NumValue{std::int64_t{0}})
            throw std::runtime_error{"NumValue: division by zero"};
        switch (promote(a.kind, b.kind)) {
            case Kind::Real:     return NumValue{a.to_real() / b.to_real()};
            case Kind::Rational: return NumValue{a.to_rational() / b.to_rational()};
            case Kind::Int:
                if (b.i != 0 && a.i % b.i == 0) return NumValue{a.i / b.i};
                return NumValue{Rational{a.i, b.i}};
        }
        return NumValue{std::int64_t{0}};
    }

    // Output: Int and Real print in decimal, Rational prints p/q (or n).
    friend auto operator<<(std::ostream& os, const NumValue& v) -> std::ostream& {
        switch (v.kind) {
            case Kind::Int:      os << v.i; break;
            case Kind::Rational: os << v.q; break;
            case Kind::Real:     os << v.d; break;
        }
        return os;
    }
};

} // namespace algebra
