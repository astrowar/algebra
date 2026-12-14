// Runner da área series da rede de testes — casos em tests/data/net_series.jsonl.
// Host-only (nunca entra no alvo embarcado). Uso: run_series_net [--emit arquivo.jsonl]
#include "case_runner.hpp"

SYMMATH_NET_MAIN_BODY("net_series.jsonl")
