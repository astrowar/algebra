// Entry-point do binário symmath_sympy_parity: análogos C++ dos testes do SymPy.
// As suítes sympy_* se autorregistram via SYM_MATH_REGISTER; o driver genérico
// suite_main seleciona pela linha argv (`symmath_sympy_parity sympy`).
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
