// Runner da área calculus da rede de testes — casos em tests/data/net_calculus.jsonl.
// Host-only (nunca entra no alvo embarcado). Uso: run_calculus_net [--emit arquivo.jsonl]
#include "case_runner.hpp"

SYMMATH_NET_MAIN_BODY("net_calculus.jsonl")
