// Entry-point mínimo do binário symmath_math_quantico (alvo ctest `math_quantico`).
// Padrão da família: runner LOCAL + TU autorregistrado via SYM_MATH_REGISTER; o driver genérico
// suite_main seleciona pela linha argv (`symmath_math_quantico quantico_1d`). Mesmo padrão de
// tests/runner_math_ode_families.cpp e tests/runner_math_calculus.cpp.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }