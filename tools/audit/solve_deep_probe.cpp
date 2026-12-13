// solve_deep_probe.cpp — RETOMADA item (2): famílias ORIGINAIS de preocupação central da área
// SOLVE (raízes ESTRANHAS e PERDIDAS, multiplicidade/grau, sistemas) sobre o HEAD corrigido.
// Report-only. Saída: JSONL por caso com raízes serializadas em s-expression própria.
#include "symmath/symmath.hpp"

#include <cstdio>
#include <random>
#include <string>
#include <vector>

using namespace symmath;

namespace {

std::mt19937_64 rng(0);
long long rand_int(long long lo, long long hi) {
  std::uniform_int_distribution<long long> d(lo, hi);
  return d(rng);
}

Expression X() { return symbol("x"); }
Expression sq(const Expression& e) { return pow(e, static_cast<long long>(2)); }

std::string ser(const Expression& e) {
  if (e.is_null()) return "null";
  auto qa = [&](const std::string& tag) {
    std::string out = "[\"" + tag + "\"";
    for (const Expression& a : e.args()) out += "," + ser(a);
    return out + "]";
  };
  switch (e.type()) {
    case NodeType::Rational: {
      const Rational r = e.rational_value();
      return "[\"rat\"," + r.numerator().to_decimal() + "," + r.denominator().to_decimal() + "]";
    }
    case NodeType::Symbol: return "[\"sym\",\"" + std::string(e.symbol_identity().text()) + "\"]";
    case NodeType::Constant: return "[\"const\",\"" + std::string(e.symbol_identity().text()) + "\"]";
    case NodeType::Add: return qa("add");
    case NodeType::Mul: return qa("mul");
    case NodeType::Pow: return qa("pow");
    case NodeType::Fn: return qa(is_custom_function(e)
                                    ? "cfn:" + std::string(custom_function_name(e).text())
                                    : "?");
    case NodeType::Extended:
      return "[\"ext\",\"" + std::string(extended_kind_name(extended_kind_of(e))) + "\"]";
    case NodeType::Complex: {
      const auto& args = e.args();
      return "[\"complex\"," + ser(args.size() > 0 ? args[0] : Expression()) + "," +
             ser(args.size() > 1 ? args[1] : Expression()) + "]";
    }
    default: return "[\"other\"]";
  }
}

struct Rec {
  std::string id, family, desc;
  Expression lhs, rhs;             // equação lhs = rhs
  std::vector<Expression> unknowns;
  std::vector<std::string> root_exprs;   // substituições devolvidas
};

std::vector<Rec> recs;

void add_case(const char* id, const char* family, const char* desc, const Expression& lhs,
              const Expression& rhs, std::vector<Expression> unknowns = {X()}) {
  Rec r{id, family, desc, lhs, rhs, std::move(unknowns)};
  const SolutionSet s = solve({cond_equal(lhs, rhs)}, r.unknowns);
  for (const auto& bindings : s.solutions)
    if (!bindings.empty()) r.root_exprs.push_back(ser(bindings.front().to));
  std::string j = "{\"id\":\""; j += id; j += "\",\"family\":\""; j += family;
  j += "\",\"desc\":\""; j += desc; j += "\",\"eq\":[[" + ser(lhs) + "," + ser(rhs) + "]]";
  j += ",\"engine\":{\"status\":\"" + std::string(solve_status_name(s.status));
  j += "\",\"failure\":\"" + std::string(failure_kind_name(s.failure));
  j += "\",\"n_solutions\":" + std::to_string(s.size());
  j += ",\"proven_empty\":" + std::string(s.proven_empty() ? "true" : "false");
  j += ",\"roots\":[";
  for (std::size_t i = 0; i < r.root_exprs.size(); ++i)
    j += (i ? "," : "") + r.root_exprs[i];
  j += "]}}";
  std::printf("%s\n", j.c_str());
  recs.push_back(std::move(r));
}

}  // namespace

int main(int argc, char** argv) {
  rng.seed(argc > 1 ? std::stoull(argv[1]) : 8080ULL);

  // ---- SE1: raízes ESTRANHAS potenciais (transformações que adicionam raízes) ----
  //(sqrt/log/abs fora do domínio polinomial → ausência honesta esperada; NUNCA valor)
  add_case("SE1-sqrt(x+3)=x-1", "SE1-extraneous", "sqrt family", sqrt(X() + number(3)), X() - number(1));
  add_case("SE1-sqrt(2x+1)=3x-2", "SE1-extraneous", "sqrt afim", sqrt(number(2) * X() + number(1)), number(3) * X() - number(2));
  add_case("SE1-(x^2-4)/(x-2)=0", "SE1-extraneous", "racional com candidato anulando den",
           (sq(X()) - number(4)) / (X() - number(2)), number(0));
  add_case("SE1-log(x)+log(x-3)=log(4)", "SE1-extraneous", "log com domínio",
           log(X()) + log(X() - number(3)), log(number(4)));
  add_case("SE1-exp(x)=0-candidato-invalido", "SE1-extraneous", "exponencial", exp(X()), number(0));
  add_case("SE1-abs(2x-1)=x+3", "SE1-extraneous", "modulo split", abs(number(2) * X() - number(1)), X() + number(3));

  // ---- SE2: raízes PERDIDAS (fatores compartilhados canceláveis) ----
  add_case("SE2-x^2=3x-perdida-0", "SE2-lost-roots", "x²=3x: raiz 0 NÃO pode sumir",
           sq(X()), number(3) * X());
  add_case("SE2-x(x-2)(x-5)=x(x-2)-fator", "SE2-lost-roots", "ambos lados fator x(x-2)",
           X() * (X() - number(2)) * (X() - number(5)), X() * (X() - number(2)));
  add_case("SE2-sin(x)=sin(2x)", "SE2-lost-branches", "JAMAIS Complete; BranchLimited/ausência ok",
           sin(X()), sin(number(2) * X()));
  add_case("SE2-sin(x)=1/2-forma-c", "SE2-lost-branches", "sin(x)=c direto (BranchLimited previsto)",
           sin(X()), rational(1, 2));

  // ---- SE3: multiplicidade & grau ----
  add_case("SE3-(x-1)^2(x-3)", "SE3-multiplicity", "raiz dupla colapsada? conjunto≠multiconjunto",
           sq(X() - number(1)) * (X() - number(3)), number(0));
  add_case("SE3-x^2+2x+1=(x+1)^2-disc0", "SE3-multiplicity", "quadrática disc=0",
           sq(X()) + number(2) * X() + number(1), sq(X() + number(1)));
  // quadráticas aleatórias com discriminante positivo/perfeito/negativo
  for (int i = 0; i < 20; ++i) {
    long long a = rand_int(1, 4), b = rand_int(-6, 6), c = rand_int(-6, 6);
    long long disc = b * b - 4 * a * c;
    add_case(("SE3-quad-" + std::to_string(i)).c_str(), "SE3-random-quadratic",
              ("a=" + std::to_string(a) + " b=" + std::to_string(b) + " c=" + std::to_string(c) +
               " disc=" + std::to_string(disc)).c_str(),
              number(a) * sq(X()) + number(b) * X() + number(c), number(0));
  }

  // ---- SE4: sistemas lineares únicos/inconsistentes/sub-determinados ----
  {
    auto sys_case = [&](const char* id, const char* desc,
                        const std::vector<Expression>& eqs) {
      const SolutionSet s = solve(eqs, {X(), symbol("y")});
      std::string j = "{\"id\":\"";
      j += id;
      j += "\",\"family\":\"SE4-systems\",\"desc\":\"";
      j += desc;
      j += "\",\"engine\":{\"status\":\"";
      j += solve_status_name(s.status);
      j += "\",\"failure\":\"";
      j += failure_kind_name(s.failure);
      j += "\",\"n_solutions\":";
      j += std::to_string(s.size());
      j += ",\"proven_empty\":";
      j += s.proven_empty() ? "true" : "false";
      j += ",\"roots\":[";
      for (std::size_t i = 0; i < s.solutions.size(); ++i) {
        std::string binding;
        for (const auto& rep : s.solutions[i]) {
          if (!binding.empty()) binding += ",";
          binding += "{\"from\":" + ser(rep.from) + ",\"to\":" + ser(rep.to) + "}";
        }
        j += (i ? "," : "");
        j += "{\"bindings\":[" + binding + "]}";
      }
      j += "]}}";
      std::printf("%s\n", j.c_str());
    };
    sys_case("SE4-unico", "x+y=3, x-y=1 → (2,1)",
             {cond_equal(X() + symbol("y"), number(3)),
              cond_equal(X() - symbol("y"), number(1))});
    sys_case("SE4-inconsistente", "x+y=1, 2x+2y=3 → vazio PROVADO",
             {cond_equal(X() + symbol("y"), number(1)),
              cond_equal(number(2) * X() + number(2) * symbol("y"), number(3))});
    sys_case("SE4-subdeterminado", "x+y=1, 2x+2y=2 → família (gap declarado?)",
             {cond_equal(X() + symbol("y"), number(1)),
              cond_equal(number(2) * X() + number(2) * symbol("y"), number(2))});
  }

  // ---- SE5: interseção de polinômios (multiplicidade cruzada) ----
  add_case("SE5-intersecao-(x-1)(x-2)-(x-1)(x-3)", "SE5-intersections",
           "raiz compartilhada x=1 deve sair uma vez", (X() - number(1)) * (X() - number(2)),
           (X() - number(1)) * (X() - number(3)));

  std::fprintf(stderr, "solve_deep_probe: %zu casos\n", recs.size());
  return 0;
}