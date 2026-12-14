// Runner da área algebra da rede de testes — casos em tests/data/net_algebra.jsonl.
// Host-only (nunca entra no alvo embarcado). Uso: run_algebra_net [--emit arquivo.jsonl]
#include "case_runner.hpp"

SYMMATH_NET_MAIN_BODY("net_algebra.jsonl")
