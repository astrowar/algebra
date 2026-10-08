#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace algebra {

// ── Rational ──────────────────────────────────────────────────────────────────
// Exact rational number p/q (reduced, q > 0).
// Fully constexpr: usable in constant expressions (C++20).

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
        if (den_ == 0) throw std::runtime_error{"Rational: division by zero"};
        reduce();
    }

    [[nodiscard]] constexpr auto numerator() const -> std::int64_t { return num_; }
    [[nodiscard]] constexpr auto denominator() const -> std::int64_t { return den_; }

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
        if (o.num_ == 0) throw std::runtime_error{"Rational: division by zero"};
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

    // Output
    friend auto operator<<(std::ostream& os, const Rational& r) -> std::ostream& {
        if (r.den_ == 1) {
            os << r.num_;
        } else {
            os << r.num_ << '/' << r.den_;
        }
        return os;
    }
};

// ── Real ──────────────────────────────────────────────────────────────────────
// Alias for double-precision floating point.

using Real = double;

} // namespace algebra
