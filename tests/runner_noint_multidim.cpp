// Entry-point do binário symmath_noint_multidim (alvo ctest `noint_multidim`).
// SUÍTE append-only do SPRINT-2 remainder da lib (E6 ranges-lista + n_integrate multidimensional):
// TU autorregistrado via SYM_MATH_REGISTER em tests/noint_multidim_test.cpp; sem argumentos o
// harness roda todos os grupos do binário. Precedente estrutural: runner_integration_campaign.cpp.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }