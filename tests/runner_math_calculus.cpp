// Entry-point mínimo do binário symmath_math_calculus (alvo ctest histórico `math_calculus`, R3).
// As suítes calculus_* se autorregistram via SYM_MATH_REGISTER; o driver genérico suite_main
// seleciona pela linha argv (`symmath_math_calculus calculus`). Runner LOCAL desta família — o mesmo
// padrão do runner_math_algebra.cpp: o runner_math_tests.cpp compartilhado só volta a existir quando o
// ÚLTIMO módulo math_* da fila for reescrito. Hoje esta família traz apenas o pin de regressão
// tests/calculus_pole_audit_test.cpp; a reescrita completa segue em docs/tests/calculus.md e readiciona
// arquivos a este mesmo add_executable.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }