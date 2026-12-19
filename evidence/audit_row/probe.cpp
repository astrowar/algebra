// Sonda de auditoria row_* (evidence/audit_row) — varre o corpus da campanha-int e imprime por caso
// se integrate() fecha SEM hipóteses (coluna 'n') e COM hipóteses paramétricas (coluna 'h').
// Formato de saída: <dsl>\t<n0|n1>\t<h0|h1>[\t<primitiva formatada quando fechou em h>]
// Uso: audit_probe.exe <corpus.txt>   (uma DSL por linha; linhas vazias/# ignoradas)
#include "expr_parser.hpp"

#include "symmath/calculus/integrate.hpp"
#include "symmath/core/format.hpp"

#include <fstream>
#include <iostream>
#include <string>

using namespace symmath;

int main(int argc, char** argv) {
  if (argc < 2) { std::cerr << "uso: probe <corpus>\n"; return 2; }
  std::ifstream in(argv[1]);
  if (!in) { std::cerr << "corpus nao achado\n"; return 2; }
  const Assumptions hip{positive(symbol("a")), real(symbol("a")), real(symbol("x"))};
  std::string line;
  while (std::getline(in, line)) {
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
    if (line.empty() || line[0] == '#') continue;
    Expression f;
    try {
      f = testing::net::parse_expression(line);
    } catch (...) {
      std::cout << line << "\tPARSE_ERR\tPARSE_ERR\n";
      continue;
    }
    int nres = 0, hres = 0;
    std::string hval;
    try {
      const IntegrationResult rn = integrate(f, symbol("x"));
      nres = (rn.resolved() && rn.status == IntegrationStatus::Closed) ? 1 : 0;
    } catch (...) { nres = -1; }
    try {
      const IntegrationResult rh = integrate(f, symbol("x"), hip);
      hres = (rh.resolved() && rh.status == IntegrationStatus::Closed) ? 1 : 0;
      if (hres) hval = format(rh.value);
    } catch (...) { hres = -1; }
    std::cout << line << "\tn" << nres << "\th" << hres;
    if (!hval.empty()) std::cout << "\t" << hval;
    std::cout << "\n";
  }
  return 0;
}