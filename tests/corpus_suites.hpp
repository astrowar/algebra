// Fachada das famílias de corpus tabelado (tests/net_corpus.hpp) para o binário consolidado
// symmath_net_regression: execução por família e contagem total, JULGADAS DENTRO DO PROCESSO.
// As suítes se autorregistram no harness com os ids históricos net_<area>.
//
// [GATE-EXTERNAL-RETIRED] esta fachada também declarava um modo de emissão JSON Lines para o
// verificador externo aposentado (`net_external_verify`); essa declaração foi removida por decisão
// do dono. Quem reescrever a frente "corpus"/"regressions" restaura apenas o julgamento in-process.
#pragma once

#include <cstddef>
#include <string_view>

#include "case_runner.hpp"

namespace symmath::testing::net {

// Executa uma família pelo nome ("equivalence", "solve", ...) ou todas se vazio.
NetRunSummary run_corpus_family(std::string_view family);

// Total de casos declarados nas tabelas (prova de cobertura caso-a-caso).
std::size_t corpus_total_cases();

}  // namespace symmath::testing::net