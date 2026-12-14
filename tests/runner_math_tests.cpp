// Binário consolidado de CENÁRIOS MATEMÁTICOS por família.
// Reúne os antigos 16 binários module_* de álgebra/engine/cálculo/solver/linalg/cross-domain/
// adversariais; o ctest invoca cada família com um filtro (`symmath_math_tests algebra`).
// Sem argumentos roda tudo. As suítes se autorregistram via SYM_MATH_REGISTER.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }