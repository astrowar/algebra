// Runner da área solve da rede de testes — casos em tests/data/net_solve.jsonl.
// Host-only (nunca entra no alvo embarcado). Uso: run_solve_net [--emit arquivo.jsonl]
#include "case_runner.hpp"

SYMMATH_NET_MAIN_BODY("net_solve.jsonl")
