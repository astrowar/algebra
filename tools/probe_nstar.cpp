// probe_nstar.cpp — BISSEÇÃO NOVA pós-VIA-D (elo 1 da cadeia QV2 landeado em f1ec91c).
// Método documentado: para profundidade n passada em argv[1], constrói cadeia esquerda pura
// de n+1 níveis (montagem iterativa, nunca foi o risco) e executa os QUATRO traversais
// recursivos candidatos a gargalo pós-destruição-iterativa: expand · differentiate ·
// format · integrate(sin-composto). Destruição vem de graça (escopo C++ ao sair).
// Uso: probe_nstar <n>  ⇒ exit 0 sobrevive; 139/segfault = acima do teto físico.
// Bisseção binária sobre n até fronteira exata; reportar op dominante (qual falha primeiro).
#include "symmath/symmath.hpp"

#include <cstdlib>
#include <cstdio>

using namespace symmath;

namespace {
Expression x() { return symbol("x"); }

Expression deep_chain(long long n) {
  Expression chain = x();
  for (long long i = 0; i < n; ++i) chain = chain + x();   // Add esquerdo puro
  return chain;
}

#define MARK(s) (std::printf("%s\n", s), std::fflush(stdout))

int run_workload(long long n) {
  const Expression chain = deep_chain(n);
  if (chain.is_null()) { MARK("step:null-chain"); return 1; }
  MARK("step:built");
  const Expression e1 = expand(chain);            // canon/expansão recursiva
  MARK("step:expand");
  const std::string s1 = format(e1);              // impressão recursiva
  MARK("step:format-expand");
  const Expression d1 = differentiate(chain, x()); // derivação recursiva
  MARK("step:differentiate");
  const std::string s2 = format(d1);
  MARK("step:format-d1");
  // integrate_node: integrando com transcendente na folha p/ gatilhar node-depth real
  Expression deep_sin = pow(sin(x()), number(2));
  for (long long i = 0; i < n; ++i) deep_sin = deep_sin + x();
  MARK("step:built-sin");
  const IntegrationResult r = integrate(deep_sin, x());
  MARK("step:integrate");
  (void)r.resolved();
  std::printf("n=%lld ok lens=%zu/%zu\n", n, s1.size(), s2.size());
  return 0;
}
}  // namespace

int main(int argc, char** argv) {
  const long long n = (argc > 1) ? std::atoll(argv[1]) : 64;
  return run_workload(n);
}