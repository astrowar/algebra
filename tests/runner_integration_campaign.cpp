// Entry-point do binário symmath_integration_campaign (alvo ctest `integration_campaign`).
// Módulo novo da CAMPANHA DE INTEGRAIS INDEFINIDAS: suíte autorregistrada via
// SYM_MATH_REGISTER em tests/integration_campaign_test.cpp; sem argumentos a harness roda
// todos os grupos do binário. Precedente estrutural: tests/runner_math_calculus.cpp.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }