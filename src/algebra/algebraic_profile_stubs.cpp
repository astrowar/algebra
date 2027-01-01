// algebraic_profile_stubs.cpp — Unsupported stubs for algebraic entry
// points whose TU is excluded by SYMMATH_ALGEBRAIC_PROFILE.
//
// Compiled only when the profile is not Full (see CMakeLists.txt).
// Every stub returns ErrorCode::Unsupported with the profile reason:
// nothing is simulated, and header-declared entry points still resolve
// at link time for consumers of a reduced profile. In particular,
// algebraic_root.cpp (compiled in every profile) forwards
// root_in_box/roots_complex to detail::root_in_box_impl /
// detail::roots_complex_impl from algebraic_complex.cpp; in Minimal
// those detail impls are stubbed here, and compose_fields (moved out
// of algebraic_root.cpp into algebraic_compositum.cpp) is stubbed
// whenever algebraic_compositum.cpp is excluded.
//
// Guards: SYMMATH_ALGEBRAIC_PROFILE_MINIMAL is defined (PRIVATE) only
// for the Minimal profile. The Full-only stubs below are compiled in
// both Minimal and Standard (this TU is not compiled in Full).

#include <symmath/algebra/algebraic.hpp>
#include "algebra/algebraic_internal.hpp"

#include <string>
#include <utility>

namespace symmath::algebraic {
namespace {

template <typename T>
Result<T> unsupported_stub(const char* message) {
  return Result<T>::make_err(ErrorCode::Unsupported, message);
}

constexpr const char* kProfileMessage =
    "excluded by SYMMATH_ALGEBRAIC_PROFILE (ROM profile)";

}  // namespace

#if defined(SYMMATH_ALGEBRAIC_PROFILE_MINIMAL)
// --- Minimal only: complex isolation, K[x] kernel, cyclotomic,
//     compositum ---------------------------------------------------------

Result<Number> detail::root_in_box_impl(const QPoly&, const RationalInterval&,
                                        const RationalInterval&, const Limits&) {
  return unsupported_stub<Number>("root_in_box_impl excluded by SYMMATH_ALGEBRAIC_PROFILE");
}
Result<std::vector<Number>> detail::roots_complex_impl(const QPoly&, const Limits&) {
  return unsupported_stub<std::vector<Number>>(
      "roots_complex_impl excluded by SYMMATH_ALGEBRAIC_PROFILE");
}

Result<DivRem> divrem(const KPoly&, const KPoly&, const Limits&) {
  return unsupported_stub<DivRem>(kProfileMessage);
}
Result<KPoly> gcd(const KPoly&, const KPoly&, const Limits&) {
  return unsupported_stub<KPoly>(kProfileMessage);
}
Result<Xgcd> xgcd(const KPoly&, const KPoly&, const Limits&) {
  return unsupported_stub<Xgcd>(kProfileMessage);
}
Result<Factorization> factor(const KPoly&, const Limits&) {
  return unsupported_stub<Factorization>(kProfileMessage);
}

Result<QPoly> cyclotomic(std::uint32_t) { return unsupported_stub<QPoly>(kProfileMessage); }
Result<QPoly> cyclotomic(std::uint32_t, const Limits&) {
  return unsupported_stub<QPoly>(kProfileMessage);
}
Result<Number> root_of_unity(std::uint32_t, std::int64_t) {
  return unsupported_stub<Number>(kProfileMessage);
}

Result<Compositum> compose_fields(const Field&, const Field&, const Limits&) {
  return unsupported_stub<Compositum>(kProfileMessage);
}
Result<QPoly> compositum_minpoly(const Compositum&) {
  return unsupported_stub<QPoly>(kProfileMessage);
}
Result<Element> primitive_element(const Compositum&) {
  return unsupported_stub<Element>(kProfileMessage);
}
Result<Element> embed_first(const Compositum&, const Element&) {
  return unsupported_stub<Element>(kProfileMessage);
}
Result<Element> embed_second(const Compositum&, const Element&) {
  return unsupported_stub<Element>(kProfileMessage);
}
Result<Element> embed(const Compositum&, const Element&) {
  return unsupported_stub<Element>(kProfileMessage);
}
Result<Number> nth_root(const Number&, std::uint32_t, BranchPolicy, const Limits&) {
  return unsupported_stub<Number>(kProfileMessage);
}
Result<Number> nth_root(const Number&, std::uint32_t, const Number&, const Limits&) {
  return unsupported_stub<Number>(kProfileMessage);
}
Result<Number> pow(const Number&, const Rational&, BranchPolicy, const Limits&) {
  return unsupported_stub<Number>(kProfileMessage);
}
#endif  // SYMMATH_ALGEBRAIC_PROFILE_MINIMAL

// --- Full only: Trager, expression, assumptions, function fields ------
// (Compiled in Minimal and Standard; excluded TUs are not.)

Result<QPoly> trager_norm(const KPoly&, const Limits&) {
  return unsupported_stub<QPoly>(kProfileMessage);
}
Result<Factorization> factor_trager(const KPoly&, const Limits&) {
  return unsupported_stub<Factorization>(kProfileMessage);
}

Result<Number> to_algebraic(const Expression&, const Limits&) {
  return unsupported_stub<Number>(kProfileMessage);
}
Result<Expression> from_algebraic(const Number&, const Limits&) {
  return unsupported_stub<Expression>(kProfileMessage);
}
Result<Expression> algebraic_reduce(const Expression&, const Limits&) {
  return unsupported_stub<Expression>(kProfileMessage);
}
Result<Truth> is_algebraic(const Expression&, const Limits&) {
  return unsupported_stub<Truth>(kProfileMessage);
}
Result<Truth> algebraic_equal(const Expression&, const Expression&, const Limits&) {
  return unsupported_stub<Truth>(kProfileMessage);
}

Result<QPoly> reduce_mod_relation(const QPoly&, const QPoly&, const Limits&) {
  return unsupported_stub<QPoly>(kProfileMessage);
}
Result<QPoly> inverse_mod_relation(const QPoly&, const Limits&) {
  return unsupported_stub<QPoly>(kProfileMessage);
}
Result<QPoly> inverse_element_mod_relation(const QPoly&, const QPoly&, const Limits&) {
  return unsupported_stub<QPoly>(kProfileMessage);
}
Result<QPoly> pow_mod_relation(const QPoly&, std::int64_t, const Limits&) {
  return unsupported_stub<QPoly>(kProfileMessage);
}
Result<SignRootResult> select_root_by_sign(const QPoly&, SignCondition, const Limits&) {
  return unsupported_stub<SignRootResult>(kProfileMessage);
}
Result<QPoly> eliminate_second(const QPoly&, const QPoly&, const Limits&) {
  return unsupported_stub<QPoly>(kProfileMessage);
}
Result<QPoly> reduce_with_chain(const QPoly&, const QPoly&, const QPoly&, const Limits&) {
  return unsupported_stub<QPoly>(kProfileMessage);
}
Result<BiPoly> reduce_bivariate(const BiPoly&, const QPoly&, const QPoly&, const Limits&) {
  return unsupported_stub<BiPoly>(kProfileMessage);
}

Result<RationalFunction> make_rational_function(const QPoly&, const QPoly&, const Limits&) {
  return unsupported_stub<RationalFunction>(kProfileMessage);
}
Result<RationalFunction> rational_function_from_poly(const QPoly&, const Limits&) {
  return unsupported_stub<RationalFunction>(kProfileMessage);
}
Result<RationalFunction> rational_function_from_rational(const Rational&, const Limits&) {
  return unsupported_stub<RationalFunction>(kProfileMessage);
}
Result<RationalFunction> add(const RationalFunction&, const RationalFunction&, const Limits&) {
  return unsupported_stub<RationalFunction>(kProfileMessage);
}
Result<RationalFunction> sub(const RationalFunction&, const RationalFunction&, const Limits&) {
  return unsupported_stub<RationalFunction>(kProfileMessage);
}
Result<RationalFunction> neg(const RationalFunction&, const Limits&) {
  return unsupported_stub<RationalFunction>(kProfileMessage);
}
Result<RationalFunction> mul(const RationalFunction&, const RationalFunction&, const Limits&) {
  return unsupported_stub<RationalFunction>(kProfileMessage);
}
Result<RationalFunction> inv(const RationalFunction&, const Limits&) {
  return unsupported_stub<RationalFunction>(kProfileMessage);
}
Result<RationalFunction> div(const RationalFunction&, const RationalFunction&, const Limits&) {
  return unsupported_stub<RationalFunction>(kProfileMessage);
}
Result<RationalFunction> pow(const RationalFunction&, std::int64_t, const Limits&) {
  return unsupported_stub<RationalFunction>(kProfileMessage);
}
Result<bool> is_zero(const RationalFunction&) {
  return unsupported_stub<bool>(kProfileMessage);
}
Result<RationalFunction> derivative(const RationalFunction&, const Limits&) {
  return unsupported_stub<RationalFunction>(kProfileMessage);
}
Result<bool> is_square_in_qx(const QPoly&, const Limits&) {
  return unsupported_stub<bool>(kProfileMessage);
}

Result<FunctionField> make_function_field(const QPoly&, const Limits&) {
  return unsupported_stub<FunctionField>(kProfileMessage);
}
Result<FunctionField> make_function_field_from_modulus(
    const std::vector<RationalFunction>&, const Limits&) {
  return unsupported_stub<FunctionField>(kProfileMessage);
}
Result<FunctionField> make_function_field_from_poly_coeffs(const std::vector<QPoly>&,
                                                           const Limits&) {
  return unsupported_stub<FunctionField>(kProfileMessage);
}

Result<FFElement> zero(const FunctionField&) { return unsupported_stub<FFElement>(kProfileMessage); }
Result<FFElement> one(const FunctionField&) { return unsupported_stub<FFElement>(kProfileMessage); }
Result<FFElement> generator(const FunctionField&) {
  return unsupported_stub<FFElement>(kProfileMessage);
}
Result<FFElement> from_rational(const FunctionField&, const Rational&) {
  return unsupported_stub<FFElement>(kProfileMessage);
}
Result<FFElement> from_polynomial(const FunctionField&, const QPoly&) {
  return unsupported_stub<FFElement>(kProfileMessage);
}
Result<FFElement> from_rational_function(const FunctionField&, const RationalFunction&) {
  return unsupported_stub<FFElement>(kProfileMessage);
}
Result<FFElement> from_ab(const FunctionField&, const RationalFunction&, const RationalFunction&) {
  return unsupported_stub<FFElement>(kProfileMessage);
}
Result<FFElement> from_coefficients(const FunctionField&,
                                    const std::vector<RationalFunction>&) {
  return unsupported_stub<FFElement>(kProfileMessage);
}
Result<FFElement> add(const FFElement&, const FFElement&) {
  return unsupported_stub<FFElement>(kProfileMessage);
}
Result<FFElement> sub(const FFElement&, const FFElement&) {
  return unsupported_stub<FFElement>(kProfileMessage);
}
Result<FFElement> neg(const FFElement&) { return unsupported_stub<FFElement>(kProfileMessage); }
Result<FFElement> mul(const FFElement&, const FFElement&) {
  return unsupported_stub<FFElement>(kProfileMessage);
}
Result<FFElement> inv(const FFElement&) { return unsupported_stub<FFElement>(kProfileMessage); }
Result<FFElement> div(const FFElement&, const FFElement&) {
  return unsupported_stub<FFElement>(kProfileMessage);
}
Result<FFElement> pow(const FFElement&, std::int64_t) {
  return unsupported_stub<FFElement>(kProfileMessage);
}
Result<bool> is_zero(const FFElement&) { return unsupported_stub<bool>(kProfileMessage); }
Result<bool> equal_same_field(const FFElement&, const FFElement&) {
  return unsupported_stub<bool>(kProfileMessage);
}
Result<FFElement> conjugate(const FFElement&) {
  return unsupported_stub<FFElement>(kProfileMessage);
}
Result<RationalFunction> norm(const FFElement&) {
  return unsupported_stub<RationalFunction>(kProfileMessage);
}
Result<FFElement> dy_dx(const FunctionField&) {
  return unsupported_stub<FFElement>(kProfileMessage);
}
Result<FFElement> derivative(const FFElement&) {
  return unsupported_stub<FFElement>(kProfileMessage);
}

}  // namespace symmath::algebraic
