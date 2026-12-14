// Binário consolidado da REDE DE REGRESSÃO: regressão dos achados auditados, propriedades
// matemáticas, funções abstratas e os seis corpus tabelados (família "corpus"). Recebe filtros
// argv (família ou nome de suíte); sem argumentos roda tudo. `--emit ARQUIVO` é o modo do
// portão externo: grava o JSONL julgado por tools/audit/verify_net_cases.py (SymPy/mpmath).
#include "harness.hpp"
#include "net/corpus_suites.hpp"

int main(int argc, char** argv) {
  if (argc > 2 && std::string(argv[1]) == "--emit")
    return symmath::testing::net::emit_all_corpus(argv[2]);
  return symmath::testing::suite_main(argc, argv);
}