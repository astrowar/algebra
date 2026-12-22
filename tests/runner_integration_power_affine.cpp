// Entry-point do binário symmath_integration_power_affine (alvo ctest
// `integration_power_affine`): regressão dura das potências afins de sen/cos/sinh/cosh.
// Suíte autorregistrada via SYM_MATH_REGISTER em tests/integration_power_affine_test.cpp;
// sem argumentos o harness roda todos os grupos do binário.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
