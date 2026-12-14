// Fachada das famílias de corpus tabelado (tests/net/net_corpus.hpp) para o binário consolidado
// symmath_net_regression: execução por família, contagem total e modo --emit para o verificador
// externo. As suítes se autorregistram no harness com os ids históricos net_<area>.
#pragma once

#include <cstddef>
#include <fstream>
#include <string>
#include <string_view>

#include "case_runner.hpp"

namespace symmath::testing::net {

// Executa uma família pelo nome ("equivalence", "solve", ...) ou todas se vazio.
NetRunSummary run_corpus_family(std::string_view family, std::ofstream* emitted = nullptr);

// Total de casos declarados nas tabelas (prova de cobertura caso-a-caso).
std::size_t corpus_total_cases();

// Modo do portão externo: roda TODOS os casos gravando JSONL p/ verify_net_cases.py.
// Retorna 0 quando não há falha dura (GAP/known-defect não derrubam o runner).
int emit_all_corpus(const std::string& path);

}  // namespace symmath::testing::net