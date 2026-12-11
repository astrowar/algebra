#pragma once
// ── Rational ──────────────────────────────────────────────────────────────────
// Exact rational number p/q (reduced, q > 0).
// Fully constexpr: usable in constant expressions (C++20).
// Split out of numeric.hpp.

#include <cstdint>
// No stream dependency: see num_value.hpp for the core-I/O rule.

namespace algebra {

class Rational {
    std::int64_t num_ = 0;
    std::int64_t den_ = 1;

    static constexpr auto gcd(std::int64_t a, std::int64_t b) -> std::int64_t {
        // std::abs is only constexpr in C++23; keep this self-contained.
        if (a < 0) a = -a;
        if (b < 0) b = -b;
        while (b) { auto t = b; b = a % b; a = t; }
        return a;
    }

    constexpr void reduce() {
        if (den_ < 0) { num_ = -num_; den_ = -den_; }
        if (num_ == 0) { den_ = 1; return; }
        auto g = gcd(num_, den_);
        num_ /= g;
        den_ /= g;
    }

public:
    constexpr Rational() = default;
    constexpr Rational(std::int64_t n) : num_{n}, den_{1} {}
    constexpr Rational(std::int64_t n, std::int64_t d) : num_{n}, den_{d} {
        // No-exceptions: a zero denominator is a poison value (den == 0), not a
        // fault. 0/0 collapses to 0; otherwise the value is marked invalid and
        // stays invalid through arithmetic. Callers that care check ok().
        if (den_ == 0) { if (num_ == 0) den_ = 1; return; }
        reduce();
    }

    [[nodiscard]] constexpr auto numerator() const -> std::int64_t { return num_; }
    [[nodiscard]] constexpr auto denominator() const -> std::int64_t { return den_; }

    // Valid iff the denominator is non-zero. A poison value (denominator 0)
    // is the no-exceptions stand-in for the division-by-zero that used to throw.
    [[nodiscard]] constexpr auto ok() const -> bool { return den_ != 0; }

    // Conversion (assumes integer value; used for exponents/degrees)
    [[nodiscard]] constexpr operator std::int64_t() const { return num_ / den_; }
    [[nodiscard]] constexpr operator int() const { return static_cast<int>(num_ / den_); }

    // Unary
    [[nodiscard]] constexpr auto operator-() const -> Rational { return Rational{-num_, den_}; }

    // Compound
    constexpr auto operator+=(const Rational& o) -> Rational& {
        num_ = num_ * o.den_ + o.num_ * den_;
        den_ = den_ * o.den_;
        reduce();
        return *this;
    }
    constexpr auto operator-=(const Rational& o) -> Rational& {
        num_ = num_ * o.den_ - o.num_ * den_;
        den_ = den_ * o.den_;
        reduce();
        return *this;
    }
    constexpr auto operator*=(const Rational& o) -> Rational& {
        num_ *= o.num_;
        den_ *= o.den_;
        reduce();
        return *this;
    }
    constexpr auto operator/=(const Rational& o) -> Rational& {
        // Guard order matters: a poison divisor (den == 0, num != 0) has a
        // non-zero numerator, so checking only o.num_ lets 1/2 /= poison fall
        // through and come back as a silent 0 — arithmetic must stay poison
        // (the contract the constructor documents).
        if (o.num_ == 0 || !o.ok() || den_ == 0) { den_ = 0; if (num_ == 0) den_ = 1; return *this; }
        num_ *= o.den_;
        den_ *= o.num_;
        reduce();
        return *this;
    }

    // Binary
    friend constexpr auto operator+(Rational a, Rational b) -> Rational { a += b; return a; }
    friend constexpr auto operator-(Rational a, Rational b) -> Rational { a -= b; return a; }
    friend constexpr auto operator*(Rational a, Rational b) -> Rational { a *= b; return a; }
    friend constexpr auto operator/(Rational a, Rational b) -> Rational { a /= b; return a; }

    // Comparison
    friend constexpr auto operator<(const Rational& a, const Rational& b) -> bool {
        return a.num_ * b.den_ < b.num_ * a.den_;
    }
    friend constexpr auto operator<=(const Rational& a, const Rational& b) -> bool {
        return a.num_ * b.den_ <= b.num_ * a.den_;
    }
    friend constexpr auto operator>(const Rational& a, const Rational& b) -> bool {
        return b < a;
    }
    friend constexpr auto operator>=(const Rational& a, const Rational& b) -> bool {
        return b <= a;
    }
    friend constexpr auto operator==(const Rational& a, const Rational& b) -> bool {
        return a.num_ * b.den_ == b.num_ * a.den_;
    }
    friend constexpr auto operator!=(const Rational& a, const Rational& b) -> bool {
        return !(a == b);
    }

};

} // namespace algebra
