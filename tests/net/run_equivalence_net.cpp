// Runner da área equivalence da rede de testes — casos em tests/data/net_equivalence.jsonl.
// Host-only (nunca entra no alvo embarcado). Uso: run_equivalence_net [--emit arquivo.jsonl]
#include "case_runner.hpp"

SYMMATH_NET_MAIN_BODY("net_equivalence.jsonl")
