// Entry-point mínimo do binário symmath_math_ode_advanced (alvo ctest `math_ode_advanced`).
// Mesma regra do runner_math_calculus.cpp / runner_math_algebra.cpp: as suítes se autorregistram via
// SYM_MATH_REGISTER e este driver genérico seleciona pela linha argv (`symmath_math_ode_advanced numeric`).
// Por que um alvo PRÓPRIO em vez de entrar no `symmath_math_solver`: a família aqui é a face DECLARADA
// das lacunas numéricas de EDO (eventos/contorno/rigidez/jacobiana), que muda junto com docs/BLOCKING.md
// §C e não com o solver simbólico — sob INFRA-TEST-SPEED, mudar a superfície de EDO avançada deve
// recompilar e rodar só isto. A reorganização familiar completa continua sendo do dono (TODO §2).
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }