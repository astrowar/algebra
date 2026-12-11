#pragma once
// ── Property interface: one Euclidean algorithm, many coefficient types ─────────
// The tree carried three near-identical Euclid loops — `igcd` (int64 via Int128),
// `rational_gcd` (cross-products in 128 bits), and the loop inside
// `Rational::gcd`. Same mathematics, different coefficient type, and each copy had
// to re-decide the honesty policy on its own: what happens at INT64_MIN, when the
// result does not fit, when the divisor is zero. R31 was exactly that divergence
// showing up as a wrong answer.
//
// The direction now: MODULE BORDERS EXPOSE A PROPERTY, SPECIALISATION STAYS INSIDE
// THE MODULE THAT OWNS THE TYPE. This header declares the concept and the single
// algorithm; each coefficient type supplies its own primitives (`eu_abs`, `eu_mod`)
// in its own module's header, where the overflow/refusal rules already live.
//
// Why refusal is part of the interface: the library never guesses. An operation that
// cannot represent its result returns std::nullopt and the caller degrades honestly
// (cancel nothing, factor nothing) instead of inventing a factor — the same contract
// the depth/poly ceilings use (DEF/R24/R25).
//
// Cost note, measured rather than assumed: this is a template in a header, so every
// instantiation emits a COMDAT copy. Those copies collapse at link (one definition T,
// several U — verified with nm on a linked binary), so the price here is archive
// bytes and compile time, NOT flash. What it buys is one place where the gcd policy
// is written; see TODO_TAMANHO_ESP32.md §T for the size accounting.
#include <concepts>
#include <cstdint>
#include <optional>
#include <utility>

namespace algebra {

// The customization point. A module that owns a coefficient type specializes this
// INSIDE itself (see numeric/int128_euclidean.hpp); every other module names the
// property and never the representation. Going through a traits type rather than free
// functions is not style: `eu_zero()`-style unqualified calls do not depend on the
// template parameter, so ordinary lookup would have to see them at the definition
// site — which is exactly the coupling we are trying to remove.
template <class T>
struct EuclideanOps;   // no definition: using it unspecialised is a compile error

template <class T>
concept ExactEuclidean = requires(const T& a, const T& b) {
    { EuclideanOps<T>::zero() } -> std::convertible_to<T>;
    { EuclideanOps<T>::abs(a) } -> std::convertible_to<std::optional<T>>;
    { EuclideanOps<T>::mod(a, b) } -> std::convertible_to<std::optional<T>>;
};

// Euclid's algorithm over any ExactEuclidean: |a|, |b|, then remainder walking. One
// implementation for every coefficient type; the checked part is the three operations
// above, which is where overflow policy belongs.
template <ExactEuclidean T>
[[nodiscard]] auto euclidean_gcd(T a, T b) -> std::optional<T> {
    auto ax = EuclideanOps<T>::abs(a);
    auto bx = EuclideanOps<T>::abs(b);
    if (!ax || !bx) return std::nullopt;      // an operand has no representable |.|: refuse
    const T zero = EuclideanOps<T>::zero();
    while (true) {
        if (*bx == zero) return ax;           // gcd(x, 0) = x
        auto r = EuclideanOps<T>::mod(*ax, *bx);
        if (!r) return std::nullopt;          // remainder not representable: refuse
        ax = bx;
        bx = *r;
    }
}

// The sequence form the content/primitive decomposition needs: gcd across a vector,
// short-circuiting at the unit as soon as it collapses (polynomial guide §6 rule).
template <ExactEuclidean T, class Rep>
[[nodiscard]] auto euclidean_gcd_range(const Rep& values, T unit) -> std::optional<T> {
    T g = EuclideanOps<T>::zero();
    for (const auto& v : values) {
        auto step = euclidean_gcd(g, static_cast<T>(v));
        if (!step) return std::nullopt;
        g = *step;
        if (g == unit) return g;              // collapsed: nothing larger to find
    }
    return g;
}

}  // namespace algebra