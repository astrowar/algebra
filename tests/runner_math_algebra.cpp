// Entry-point mínimo do binário symmath_math_algebra (alvo ctest histórico `math_algebra`, R3).
// As cinco suítes algebra_* se autorregistram via SYM_MATH_REGISTER; o driver genérico suite_main
// seleciona pela linha argv (`symmath_math_algebra algebra`). Runner LOCAL desta família — o
// runner_math_tests.cpp compartilhado só volta a existir quando o ÚLTIMO módulo math_* da fila for
// reescrito (décisão adiada de propósito para não acordar alvos comentados prematuramente).
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }