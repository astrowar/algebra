// Entry-point mínimo do binário symmath_math_ode_families (alvo ctest `math_ode_families`).
// As suítes desta família se autorregistram via SYM_MATH_REGISTER; o driver genérico suite_main
// seleciona pela linha argv (`symmath_math_ode_families ode_families`). Runner LOCAL da família —
// mesmo padrão de tests/runner_math_calculus.cpp e tests/runner_math_ode_advanced.cpp: o runner
// compartilhado só volta a existir quando o ÚLTIMO módulo math_* da fila for reescrito.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }