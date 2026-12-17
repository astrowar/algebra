// Entry-point do binário symmath_integration_frontier (alvo ctest `integration_frontier`).
// Módulo da FRONTEIRA DE COBERTURA de integrais indefinidas (Entregável 2 da missão do dono):
// suíte autorregistrada via SYM_MATH_REGISTER em tests/integration_frontier_test.cpp; sem
// argumentos o harness roda todos os grupos do binário. Precedente: runner_integration_campaign.cpp.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
