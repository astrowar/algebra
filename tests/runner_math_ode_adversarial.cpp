// Entry-point do binário symmath_math_ode_adversarial (alvo ctest `math_ode_adversarial`).
// Os TUs de tests/ode/** se autorregistram via SYM_MATH_REGISTER; o driver genérico suite_main
// seleciona pela linha argv (`symmath_math_ode_adversarial ode_adversarial` roda a família toda).
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }