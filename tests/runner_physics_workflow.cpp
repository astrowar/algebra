// Entry-point mínimo do binário symmath_physics_workflow (alvo ctest
// `physics_workflow`): workflow encadeado de álgebra/diferencial estilo
// física/engenharia (estágios 1–6). A suíte se autorregistra via
// SYM_MATH_REGISTER; o driver genérico suite_main seleciona pela linha argv.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
