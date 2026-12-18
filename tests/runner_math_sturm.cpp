// Entry-point mínimo do binário symmath_math_sturm (alvo ctest `math_sturm`). A suíte
// sturm_isolation se autorregistra via SYM_MATH_REGISTER; o driver genérico suite_main
// seleciona pela linha argv — mesma receita append-only dos runners de família recentes.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }