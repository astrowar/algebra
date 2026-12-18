// Entry-point mínimo do binário symmath_math_ndsolve_parity (alvo ctest `math_ndsolve_parity`).
// A suíte desta família se autorregistra via SYM_MATH_REGISTER; o driver genérico suite_main
// seleciona pela linha argv (`symmath_math_ndsolve_parity ndsolve_parity`). Runner LOCAL da
// família — mesmo padrão de tests/runner_math_ode_target_families.cpp.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }