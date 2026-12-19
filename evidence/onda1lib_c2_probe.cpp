// onda1-lib C2: sonda da face PUBLICA FINAL — mede o que rational_reduce_report de verdade
// publica nos 4 componentes da hessiana Ex6.7 + casos auxiliares que a suíte vai pinar como
// goldens (idempotencia, caminho feliz simples, recusas nomeadas). Complementa
// evidence/onda1_reduce_proto5_measure.txt (que media o PROTO inline, nao a lib).
#include <cstdio>
#include <string>

#include "symmath/algebra/rational.hpp"
#include "symmath/calculus/vector_ops.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"

using namespace symmath;

static std::string txt(const Expression& e) {
  if (e.is_null()) return "<null>";
  std::size_t n = format_into(e, nullptr, 0);
  std::string b(n + 1, '\0');
  format_into(e, b.data(), b.size());
  b.resize(n);
  return b;
}

int main() {
  auto x = symbol("x");
  auto y = symbol("y");
  Expression num = make_mul({x, y,
                             make_add({make_pow(x, number(2)),
                                      make_mul({number(-1), make_pow(y, number(2))})})});
  Expression den = make_add({make_pow(x, number(2)), make_pow(y, number(2))});
  Expression g = make_mul({num, make_pow(den, number(-1))});

  HessianResult r = hessian(g, std::vector<DiffVar>{diff_var(x), diff_var(y)});
  printf("certainty=%s rows=%lld cols=%lld\n", hessian_certainty_name(r.certainty),
         static_cast<long long>(r.hessian.rows()), static_cast<long long>(r.hessian.cols()));
  for (long long i = 1; i <= r.hessian.rows(); ++i)
    for (long long j = 1; j <= r.hessian.cols(); ++j) {
      Expression c = r.hessian.at(i, j);
      std::printf("--- H[%lld][%lld] cru %zu B ---\n%s\n", i, j, txt(c).size(), txt(c).c_str());
      FrontierReport rep = rational_reduce_report(c);
      const std::string s = txt(rep.expression);
      std::printf("REDUZIU failed=%d kind=%d reason=%s TAMANHO=%zu\n   %s\n",
                  static_cast<int>(rep.failed()), static_cast<int>(rep.failure),
                  rep.reason ? rep.reason : "<null>", s.size(), s.c_str());
      // idempotencia: reduzir de novo deve estabilizar byte-a-byte
      FrontierReport rep2 = rational_reduce_report(rep.expression);
      std::printf("REDUZIU2 failed=%d TAMANHO=%zu IGUAL=%d\n",
                  static_cast<int>(rep2.failed()), txt(rep2.expression).size(),
                  static_cast<int>(txt(rep2.expression) == s));
    }

  std::printf("\n=== casos auxiliares ===\n");
  const Expression poly = make_mul({make_pow(x, number(2)), y});
  FrontierReport rp = rational_reduce_report(poly);
  std::printf("poly x^2*y      failed=%d TAMANHO=%zu\n   %s\n",
              static_cast<int>(rp.failed()), txt(rp.expression).size(), txt(rp.expression).c_str());
  Expression frac = make_add({make_pow(x, number(-1)), make_pow(y, number(-1))});
  FrontierReport rf = rational_reduce_report(frac);
  std::printf("1/x+1/y         failed=%d TAMANHO=%zu\n   %s\n",
              static_cast<int>(rf.failed()), txt(rf.expression).size(), txt(rf.expression).c_str());
  Expression inteiro = number(7);
  FrontierReport ri = rational_reduce_report(inteiro);
  std::printf("inteiro 7       failed=%d TAMANHO=%zu\n   %s\n",
              static_cast<int>(ri.failed()), txt(ri.expression).size(), txt(ri.expression).c_str());

  struct BadCase { const char* nome; Expression e; };
  const BadCase bad[] = {
      {"nula", Expression()},
      {"expoente_fracionario", make_pow(x, rational(1, 2))},
      {"aproximado_NS05", approximate(Numeric{0.5})},
      {"expoente_65", make_pow(x, number(65))},
  };
  for (const BadCase& bc : bad) {
    FrontierReport rb = rational_reduce_report(bc.e);
    std::printf("%-20s failed=%d kind=%d reason=%s eco_entrada=%d\n", bc.nome,
                static_cast<int>(rb.failed()), static_cast<int>(rb.failure),
                rb.reason ? rb.reason : "<null>",
                static_cast<int>(rb.expression.type() == bc.e.type()));
  }
  // bases > 8: nove denominadores estruturais distintos em uma soma
  std::vector<Expression> termos;
  for (int k = 1; k <= 9; ++k)
    termos.push_back(make_pow(make_add({x, number(k)}), number(-1)));
  FrontierReport rb = rational_reduce_report(make_add(termos));
  std::printf("%-20s failed=%d kind=%d reason=%s\n", "bases_gt_8",
              static_cast<int>(rb.failed()), static_cast<int>(rb.failure),
              rb.reason ? rb.reason : "<null>");
  // folhas > 64: produto de 7 binomios distribui em 2^7 = 128 folhas
  std::vector<Expression> fatores;
  for (int k = 0; k < 7; ++k) fatores.push_back(make_add({x, y}));
  FrontierReport rl = rational_reduce_report(make_mul(fatores));
  std::printf("%-20s failed=%d kind=%d reason=%s\n", "folhas_gt_64",
              static_cast<int>(rl.failed()), static_cast<int>(rl.failure),
              rl.reason ? rl.reason : "<null>");
  return 0;
}
