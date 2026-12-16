// Binário consolidado de CONTRATOS (camada API/usabilidade).
// Reúne os antigos alvos separados symmath_api_test, symmath_usage_test, physics_math_test e os
// 7 testes core_*; o ctest invoca cada grupo com um filtro (`symmath_contract_tests core`, por
// exemplo). Sem argumentos roda tudo. As suítes se autorregistram via SYM_MATH_REGISTER.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }