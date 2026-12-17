// Entry-point do binário symmath_transformation_stress (alvo ctest `transformation_stress`).
// Módulo da CAMPANHA DE ESTRESSE DAS TRANSFORMAÇÕES: suíte autorregistrada via
// SYM_MATH_REGISTER em tests/transformation_stress_test.cpp; sem argumentos o harness roda
// todas as suítes do binário. Precedente estrutural: tests/runner_integration_campaign.cpp.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }