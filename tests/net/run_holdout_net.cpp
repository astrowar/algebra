// Runner da área holdout da rede de testes — casos em tests/data/holdout50.jsonl.
// Host-only (nunca entra no alvo embarcado). Uso: run_holdout_net [--emit arquivo.jsonl]
#include "case_runner.hpp"

SYMMATH_NET_MAIN_BODY("holdout50.jsonl")
