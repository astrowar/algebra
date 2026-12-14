// Binário consolidado da REDE DE REGRESSÃO: regressão dos achados auditados, propriedades
// matemáticas e funções abstratas. Recebe filtros argv (família ou nome de suíte); sem
// argumentos roda tudo. Os runners de corpus JSONL migram para cá na fase seguinte.
#include "harness.hpp"

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }