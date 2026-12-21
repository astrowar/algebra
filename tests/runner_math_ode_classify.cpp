// Entry-point mínimo do binário symmath_math_ode_classify (alvo ctest `math_ode_classify`).
// As suítes se autorregistram via SYM_MATH_REGISTER; o driver genérico suite_main
// seleciona pela linha argv (`symmath_math_ode_classify ode_classify`).
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
