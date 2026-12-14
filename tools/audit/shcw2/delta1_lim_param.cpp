// delta1_lim_param.cpp — Onda 2 / Delta 1: verificação EXATA dos 4 casos paramétricos
// de LIMITES que ficaram UNVERIFIABLE-PARAMETRIC em Onda 1 (§9 #4 da spec).
// Estratégia: (1) comportamento SIMBÓLICO atual documentado; (2) INSTANCIAÇÃO com valores
// racionais concretos p/ parâmetros (o limite resultante passa a ter referência numérica
// independente); (3) rota ASSUMPTIONS (positive/nonzero declaradas) para checar se a API
// altera o comportamento — se não alterar, isso é gap nomeado, não bloqueio silencioso.
// Base compilada: worktree descartável C:/dev/algebra-shc-w2 @ 467de06.
#include "symmath/symmath.hpp"

#include <cstdio>
#include <string>

using namespace symmath;

namespace {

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
    case NodeType::Fn: return qa(std::string(fn_kind_name(e.fn_kind())));
    case NodeType::Extended:
      return "[\"ext\",\"" + std::string(extended_kind_name(extended_kind_of(e))) + "\"]";
    default: return "[\"other\"]";
  }
}

void emit(const char* id, const char* variant, const Expression& f, const Expression& target,
          DirectionKind dir, const LimitResult& r) {
  std::printf("{\"id\":\"%s\",\"variant\":\"%s\",\"f\":%s,\"point\":%s,"
              "\"direction\":\"%s\",\"engine\":{\"status\":\"%s\",\"failure\":\"%s\","
              "\"value\":%s,\"ncond\":%d}}\n",
              id, variant, ser(f).c_str(), ser(target).c_str(),
              direction_kind_name(dir), limit_status_name(r.status),
              failure_kind_name(r.failure), r.value.is_null() ? "null" : ser(r.value).c_str(),
              static_cast<int>(r.conditions.items().size()));
  std::fflush(stdout);
}

Expression X() { return symbol("x"); }
Expression inv(const Expression& e) { return pow(e, number(-1)); }
LimitPoint mkpt(Expression target, DirectionKind d) {
  return LimitPoint{X(), target, Direction{d}};
}

}  // namespace

int main() {
  // ---------- A13: sin(a*x)/x @ 0 = a ----------
  {
    const Expression a = symbol("a");
    emit("A13-sin-a-x-over-x-0", "symbolic-nohyp", sin(make_mul({a, X()})) / X(), number(0),
         DirectionKind::TwoSided, limit(sin(make_mul({a, X()})) / X(), mkpt(number(0), DirectionKind::TwoSided)));
    for (auto [num, den] : {std::pair<long long, long long>{2, 1}, {-7, 3}, {1, 5}}) {
      const Expression av = rational(num, den);
      emit("A13-sin-a-x-over-x-0", ("inst-a=" + std::to_string(num) + "/" + std::to_string(den)).c_str(),
           sin(make_mul({av, X()})) / X(), number(0), DirectionKind::TwoSided,
           limit(sin(make_mul({av, X()})) / X(), mkpt(number(0), DirectionKind::TwoSided)));
    }
    // rota ASSUMPTIONS: positive(a)+nonzero(a) declaradas — o motor consome?
    const Assumptions hyp{positive(symbol("a")), nonzero(symbol("a"))};
    emit("A13-sin-a-x-over-x-0", "symbolic-hyp-pos-nonzero", sin(make_mul({a, X()})) / X(), number(0),
         DirectionKind::TwoSided,
         limit(sin(make_mul({a, X()})) / X(), mkpt(number(0), DirectionKind::TwoSided), hyp));
  }
  // ---------- B09: (exp(a*x)-1)/x @ 0 = a ----------
  {
    const Expression a = symbol("a");
    emit("B09-exp-a-x-1-over-x-0", "symbolic-nohyp", (exp(make_mul({a, X()})) - number(1)) / X(), number(0),
         DirectionKind::TwoSided,
         limit((exp(make_mul({a, X()})) - number(1)) / X(), mkpt(number(0), DirectionKind::TwoSided)));
    for (auto [num, den] : {std::pair<long long, long long>{2, 1}, {-7, 3}}) {
      const Expression av = rational(num, den);
      emit("B09-exp-a-x-1-over-x-0",
           ("inst-a=" + std::to_string(num) + "/" + std::to_string(den)).c_str(),
           (exp(make_mul({av, X()})) - number(1)) / X(), number(0), DirectionKind::TwoSided,
           limit((exp(make_mul({av, X()})) - number(1)) / X(), mkpt(number(0), DirectionKind::TwoSided)));
    }
    const Assumptions hyp{positive(symbol("a"))};
    emit("B09-exp-a-x-1-over-x-0", "symbolic-hyp-pos", (exp(make_mul({a, X()})) - number(1)) / X(),
         number(0), DirectionKind::TwoSided,
         limit((exp(make_mul({a, X()})) - number(1)) / X(), mkpt(number(0), DirectionKind::TwoSided), hyp));
  }
  // ---------- B02: (exp(a*x)-exp(b*x))/x @ 0 = a-b ----------
  {
    const Expression a = symbol("a"), b = symbol("b");
    emit("B02-exp-ax-exp-bx-over-x-0", "symbolic-nohyp",
         (exp(make_mul({a, X()})) - exp(make_mul({b, X()}))) / X(), number(0), DirectionKind::TwoSided,
         limit((exp(make_mul({a, X()})) - exp(make_mul({b, X()}))) / X(), mkpt(number(0), DirectionKind::TwoSided)));
    struct AB { long long an, ad; long long bn, bd; };
    for (auto v : {AB{2, 1, -3, 1}, AB{7, 3, 1, 1}}) {
      emit("B02-exp-ax-exp-bx-over-x-0",
           ("inst-a=" + std::to_string(v.an) + "/" + std::to_string(v.ad) + ",b=" +
            std::to_string(v.bn) + "/" + std::to_string(v.bd)).c_str(),
           (exp(make_mul({rational(v.an, v.ad), X()})) - exp(make_mul({rational(v.bn, v.bd), X()}))) / X(),
           number(0), DirectionKind::TwoSided,
           limit((exp(make_mul({rational(v.an, v.ad), X()})) - exp(make_mul({rational(v.bn, v.bd), X()}))) / X(),
                 mkpt(number(0), DirectionKind::TwoSided)));
    }
    const Assumptions hyp{positive(symbol("a"))};
    emit("B02-exp-ax-exp-bx-over-x-0", "symbolic-hyp-pos-a",
         (exp(make_mul({a, X()})) - exp(make_mul({b, X()}))) / X(), number(0), DirectionKind::TwoSided,
         limit((exp(make_mul({a, X()})) - exp(make_mul({b, X()}))) / X(), mkpt(number(0), DirectionKind::TwoSided),
               hyp));
  }
  // ---------- A16: (1+z/x)^x @ 0 — indeterminada z^0*inf ----------
  {
    const Expression z = symbol("z");
    emit("A16-1-z-x-pow-x-0", "symbolic-nohyp-two", pow(number(1) + z / X(), X()), number(0),
         DirectionKind::TwoSided,
         limit(pow(number(1) + z / X(), X()), mkpt(number(0), DirectionKind::TwoSided)));
    for (auto [num, den] : {std::pair<long long, long long>{5, 1}, {1, 2}}) {
      const Expression zv = rational(num, den);
      emit("A16-1-z-x-pow-x-0", ("inst-z=" + std::to_string(num) + "/" + std::to_string(den)).c_str(),
           pow(number(1) + zv / X(), X()), number(0), DirectionKind::FromAbove,
           limit(pow(number(1) + zv / X(), X()), mkpt(number(0), DirectionKind::FromAbove)));
    }
    // z negativo: base 1+z/x negativa em vizinhança 0+ -> domínio real quebrado
    emit("A16-1-z-x-pow-x-0", "inst-z=-5-above", pow(number(1) + rational(-5, 1) / X(), X()),
         number(0), DirectionKind::FromAbove,
         limit(pow(number(1) + rational(-5, 1) / X(), X()), mkpt(number(0), DirectionKind::FromAbove)));
    const Assumptions hyp{positive(symbol("z"))};
    emit("A16-1-z-x-pow-x-0", "symbolic-hyp-pos-z-above", pow(number(1) + z / X(), X()), number(0),
         DirectionKind::FromAbove,
         limit(pow(number(1) + z / X(), X()), mkpt(number(0), DirectionKind::FromAbove), hyp));
  }
  return 0;
}