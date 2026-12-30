// algebra_refine_literal — refine sob hipoteses com expoentes na FORMA DO
// REPL: o REPL construi `1/2` como mul(1, 2^(-1)) (divisao vira potencia),
// nao como no Rational da fabrica sqrt(). As regras de radical
// (power_radical_rule/product_square_rule) avaliam expoentes via
// literal_rational() — estes pins travam essa ponte REPL<->lib e as guardas
// que a acompanham (produto unitario, positive, expoente 1/2).
#include "harness.hpp"

#include <symmath/algebra/simplify.hpp>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }
Expression N(long long v) { return number(v); }

void test_repl_division_exponent_forms() {
  const auto positive_x = assumptions({positive(X())});
  // sqrt(x^2) digitado: (x^2)^(2^(-1))
  check(refine(pow(pow(X(), 2), make_pow(N(2), N(-1))), positive_x) == X(),
        "refine((x^2)^(2^(-1))) sob positive(x) == x (forma divisao do REPL)");
  // 1/2 digitado como mul(1, 2^(-1))
  check(refine(pow(pow(X(), 2), mul({N(1), make_pow(N(2), N(-1))})), positive_x) == X(),
        "refine((x^2)^(1/2)) sob positive(x) == x (mul(1, 2^(-1)))");
  // forma produto: (x*x)^(1/2)
  check(refine(pow(mul({X(), X()}), make_pow(N(2), N(-1))), positive_x) == X(),
        "refine((x*x)^(2^(-1))) sob positive(x) == x (product_square_rule)");
}

void test_guards_hold() {
  const auto positive_x = assumptions({positive(X())});
  const Expression square_root = pow(pow(X(), 2), rational(1, 2));
  check(refine(square_root, Assumptions{}) == square_root,
        "sem positive(x), sqrt(x^2) fica fiel (seria |x|, nao x)");
  check(refine(pow(pow(X(), 3), rational(1, 2)), positive_x) ==
            pow(pow(X(), 3), rational(1, 2)),
        "(x^3)^(1/2) nao colapsa: produto dos expoentes nao e 1");
  check(refine(pow(mul({X(), Y()}), rational(1, 2)), positive_x) ==
            pow(mul({X(), Y()}), rational(1, 2)),
        "(x*y)^(1/2) sob so positive(x) fica fiel (y sem hipotese)");
// REVIEW(contract)[CONFIRMED]: only != X() is asserted, so any non-X() form (including a wrong one) passes; probe returns pow(x,4); expected an exact equality pin for (x*x)^2 under positive(x).
  check(refine(pow(mul({X(), X()}), N(2)), positive_x) != X(),
        "(x*x)^2 nao colapsa para x: expoente 2 nao e 1/2 (pode reescrever para x^4)");
}

int symmath_suite_algebra_refine_literal() {
  test_repl_division_exponent_forms();
  test_guards_hold();
  return failures() == 0 ? 0 : 1;
}

SYM_MATH_REGISTER("algebra_refine_literal", "algebra", symmath_suite_algebra_refine_literal)
}  // namespace
