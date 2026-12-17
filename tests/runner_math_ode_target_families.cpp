// Entry-point mínimo do binário symmath_math_ode_target_families (alvo ctest `math_ode_target_families`).
// As suítes desta família se autorregistram via SYM_MATH_REGISTER; o driver genérico suite_main
// seleciona pela linha argv (`symmath_math_ode_target_families ode_target_families`). Runner LOCAL
// da família — mesmo padrão de tests/runner_math_calculus.cpp e tests/runner_math_ode_families.cpp.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }