// Entry-point mínimo do binário symmath_sistemas_nl (alvo ctest `sistemas_nl`).
// A suíte se autorregitra via SYM_MATH_REGISTER; o driver genérico suite_main seleciona pela
// linha argv (`symmath_sistemas_nl sistemas_nl`). Runner LOCAL da família — mesmo padrão de
// tests/runner_math_ndsolve_parity.cpp.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }