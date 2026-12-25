// Entry-point mínimo do binário symmath_pauli_workflow (alvo ctest
// `pauli_workflow`): workflow encadeado Dirac -> Hamiltoniano de Pauli
// (estágios 1-5 + nível 3). A suíte se autorregistra via SYM_MATH_REGISTER;
// o driver genérico suite_main seleciona pela linha argv.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
