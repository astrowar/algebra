// Entry-point mínimo do binário symmath_math_solver (alvo ctest histórico `math_solver`, R3).
// As suítes solver_* se autorregistram via SYM_MATH_REGISTER; o driver genérico suite_main
// seleciona pela linha argv (`symmath_math_solver solver`). Runner LOCAL da família — mesma regra
// do runner_math_algebra até a fusão final dos runners compartilhados.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
