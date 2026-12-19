// Sonda de ATRIBUIÇÃO por trace (evidence/audit_row): compila contra lib SYMMATH_TRACE=ON.
// Para cada DSL imprime os estágios TRACE_STEP gravados durante integrate() sem hipóteses.
#include "expr_parser.hpp"

#include "symmath/calculus/integrate.hpp"
#include "internal/trace.hpp"

#include <fstream>
#include <iostream>
#include <string>

using namespace symmath;

int main(int argc, char** argv) {
  if (argc < 2) return 2;
  std::ifstream in(argv[1]);
  std::string line;
  while (std::getline(in, line)) {
    while (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty() || line[0] == '#') continue;
    Expression f;
    try { f = testing::net::parse_expression(line); } catch (...) {
      std::cout << line << "\tPARSE_ERR\n"; continue;
    }
    symmath::trace_clear();
    int res = 0;
    try {
      const IntegrationResult r = integrate(f, symbol("x"));
      res = (r.resolved() && r.status == IntegrationStatus::Closed) ? 1 : 0;
    } catch (...) {}
    std::cout << line << "\tclosed=" << res << "\t";
    bool first = true;
    for (const auto& st : symmath::trace_drain()) {
      if (!first) std::cout << " -> ";
      first = false;
      std::cout << st.stage;
    }
    std::cout << "\n";
  }
  return 0;
}