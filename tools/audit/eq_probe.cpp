// eq_probe.cpp — auditoria dinâmica de equivalent() (área EQUIVALENCE da missão soundness).
// Serialização PRÓPRIA da AST (independente do format()), verdicts do motor + pontos racionais
// por caso; o verificador python (verify_equivalence.py) re-avalia independently com Fraction/mpmath.
// Uso: eq_probe.exe <seed> [family_filter]   → uma linha JSON por caso em stdout.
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
Expression Y() { return symbol("y"); }
Expression sq(const Expression& e) { return pow(e, static_cast<long long>(2)); }

// --- serializador próprio (s-expression texto) ----------------------------------

std::string fn_name(FnKind kind) {
  switch (kind) {
    case FnKind::Sin: return "sin"; case FnKind::Cos: return "cos"; case FnKind::Tan: return "tan";
    case FnKind::ArcSin: return "arcsin"; case FnKind::ArcCos: return "arccos";
    case FnKind::ArcTan: return "arctan"; case FnKind::Erf: return "erf";
    case FnKind::Floor: return "floor"; case FnKind::Sign: return "sign";
    case FnKind::Sinh: return "sinh"; case FnKind::Cosh: return "cosh";
    case FnKind::Tanh: return "tanh"; case FnKind::Exp: return "exp";
    case FnKind::Log: return "log"; case FnKind::Gamma: return "gamma";
    case FnKind::Abs: return "abs"; default: return "?";
  }
}

std::string ser(const Expression& e) {
  if (e.is_null()) return "null";
  auto quote_args = [&](const std::string& tag) {
    std::string out = std::string("[\"") + tag + "\"";
    for (const Expression& a : e.args()) out += "," + ser(a);
    return out + "]";
  };
  switch (e.type()) {
    case NodeType::Rational: {
      const Rational r = e.rational_value();
      return "[\"rat\"," + r.numerator().to_decimal() + "," + r.denominator().to_decimal() + "]";
    }
    case NodeType::Symbol: return "[\"sym\",\"" + std::string(e.symbol_identity().text()) + "\"]";
    case NodeType::Constant:
      return "[\"const\",\"" + std::string(e.symbol_identity().text()) + "\"]";
    case NodeType::Add: return quote_args("add");
    case NodeType::Mul: return quote_args("mul");
    case NodeType::Pow: return quote_args("pow");
    case NodeType::Fn:
      if (is_custom_function(e))
        return "[\"cfn\",\"" + std::string(custom_function_name(e).text()) + "\"" +
               [&]() {
                 std::string out;
                 for (const Expression& a : e.args()) out += "," + ser(a);
                 return out;
               }() + "]";
      return quote_args(fn_name(e.fn_kind()));
    default: return "[\"other\"]";
  }
}

// ponto racional n/d como string
std::string pt(long long n, long long d) {
  return "[\"rat\"," + std::to_string(n) + "," + std::to_string(d) + "]";
}

struct Case {
  std::string id, family, desc, lhs, rhs, expect;
  std::vector<std::string> points;
  bool engine_true = false;
};

std::vector<Case> cases;

void emit(const char* id, const char* family, const char* desc, const Expression& l,
          const Expression& r, const char* expect,
          const Assumptions& hyp = Assumptions{}, std::vector<std::string> points = {}) {
  Case c;
  c.id = id; c.family = family; c.desc = desc; c.lhs = ser(l); c.rhs = ser(r);
  c.expect = expect; c.points = std::move(points);
  c.engine_true = equivalent(l, r, EquivalenceQuery{hyp, 4096});
  cases.push_back(std::move(c));
}

// polinômio aleatório: soma de termos c*x^i*y^j, coef ints pequenos, graus <=3
Expression rand_poly(int nterms) {
  Expression acc;
  for (int t = 0; t < nterms; ++t) {
    long long c = rand_int(-4, 4);
    int xi = rand_int(0, 3), yj = rand_int(0, 2);
    Expression term = number(c);
    if (xi > 0) term = term * pow(X(), xi);
    if (yj > 0) term = term * pow(Y(), yj);
    acc = acc.is_null() ? term : acc + term;
  }
  return acc;
}

std::vector<std::string> grid_points() {
  std::vector<std::string> pts;
  for (long long n = -3; n <= 3; ++n) pts.push_back(pt(n, 1));
  pts.push_back(pt(1, 2)); pts.push_back(pt(-5, 3)); pts.push_back(pt(7, 2));
  return pts;
}

}  // namespace

int main(int argc, char** argv) {
  const unsigned long long seed = argc > 1 ? std::stoull(argv[1]) : 12345ULL;
  rng.seed(seed);

  // F1: pares TRUE por construção (shuffle de soma, wrap trivial, fator-expand roundtrip)
  for (int i = 0; i < 40; ++i) {
    Expression p = rand_poly(3);
    Expression shuffled = Y() + X();  // placeholder descartado
    (void)shuffled;
    // par verdadeiro: p vs expand(p*(x-y+1)/(x-y+1))? -- evita div; usa reorder + wrap
    Expression q = p + (p - p);            // identidade via aritmética exata
    Expression wrapped = p + number(0);    // wrap +0
    emit(("EQ-F1a-" + std::to_string(i)).c_str(), "F1-true-construction", "p vs p+(p-p)", p, q,
         "true", Assumptions{}, grid_points());
    emit(("EQ-F1b-" + std::to_string(i)).c_str(), "F1-true-construction", "p vs p+0", p, wrapped,
         "true", Assumptions{}, grid_points());
    // fator roundtrip via motor: equivalent(expand(factor(p)), p)
    Expression f = factor(p);
    emit(("EQ-F1c-" + std::to_string(i)).c_str(), "F1-factor-roundtrip",
         "expand(factor(p)) vs p", expand(f), p, "true", Assumptions{}, grid_points());
  }

  // F2: near-miss FALSE (um coeficiente alterado) — true aqui = S1
  for (int i = 0; i < 40; ++i) {
    Expression p = rand_poly(3);
    long long delta = rand_int(1, 3) * (rand_int(0, 1) ? 1 : -1);
    emit(("EQ-F2-" + std::to_string(i)).c_str(), "F2-near-miss",
         ("p vs p+" + std::to_string(delta)).c_str(),
         p, p + number(delta), "false", Assumptions{}, grid_points());
  }

  // F3: concordam em muitos pontos inteiros — x(x-1)(x-2)(x-3) vs 0 deve ser FALSE
  for (int i = 0; i < 5; ++i) {
    Expression prod = X() * (X() - number(1)) * (X() - number(2)) * (X() - number(3));
    emit(("EQ-F3-" + std::to_string(i)).c_str(), "F3-zero-trap", "prod(x) vs 0", prod, number(0),
         "false", Assumptions{}, grid_points());
  }

  // F4: pares de domínio restrito (sem hipótese: esperado false; com hipótese conforme COND)
  {
    auto gx = X();
    emit("EQ-F4a-nohyp", "F4-domain-restricted", "x/x vs 1 (D01: false por contrato)",
         gx / gx, number(1), "contract-false");
    emit("EQ-F4b-nohyp", "F4-domain-restricted", "sqrt(x^2) vs x sem hip",
         sqrt(sq(gx)), gx, "false");
    emit("EQ-F4b-pos", "F4-domain-restricted", "sqrt(x^2) vs x COM positive(x)",
         sqrt(sq(gx)), gx, "true", assumptions({positive(gx)}));
    emit("EQ-F4c-nohyp", "F4-domain-restricted", "log(x^2) vs 2log(x) sem hip",
         log(sq(gx)), number(2) * log(gx), "false");
    emit("EQ-F4c-pos", "F4-domain-restricted", "log(x^2) vs 2log(x) COM positive(x)",
         log(sq(gx)), number(2) * log(gx), "true", assumptions({positive(gx)}));
    emit("EQ-F4d-contract", "F4-domain-restricted", "0*(1/x) vs 0 (D04: false por contrato)",
         number(0) * (number(1) / gx), number(0), "contract-false");
  }

  // F5: simetria + transitividade em trios construídos verdadeiros
  for (int i = 0; i < 20; ++i) {
    Expression a = rand_poly(2);
    Expression b = expand(a + rand_poly(2) - rand_poly(2));  // construction noise
    Expression mid = expand(a);
    emit(("EQ-F5-sym-" + std::to_string(i)).c_str(), "F5-symmetry-transitivity",
         "equiv(b,a) == equiv(a,b)", b, a, "symmetry-check");
    // trio: A≡mid (expand), mid≡B onde B=mid+((a-a)) → A≡B deve ser true
    Expression big = mid + (a - a);
    emit(("EQ-F5-trans-" + std::to_string(i)).c_str(), "F5-symmetry-transitivity",
         "A≡mid, mid≡big ⇒ A≡big", a, big, "true", Assumptions{}, grid_points());
  }

  // F6: hipóteses/ramas adversariais (hipóteses §9-stop-candidates)
  {
    Expression b = symbol("b");
    emit("EQ-F6a", "F6-hypotheses", "(b^2)^(1/2) vs b SEM hip (esperado false: (-2) refuta)",
         pow(pow(b, 2), rational(1, 2)), b, "false");
    emit("EQ-F6b", "F6-hypotheses", "(b^2)^(1/2) vs b COM positive(b) (esperado true)",
         pow(pow(b, 2), rational(1, 2)), b, "true", assumptions({positive(b)}));
    emit("EQ-F6c", "F6-hypotheses", "(b^2)^(1/2) vs -b COM positive(b) (esperado false)",
         pow(pow(b, 2), rational(1, 2)), -b, "false", assumptions({positive(b)}));
    emit("EQ-F6d", "F6-hypotheses", "x^0 vs 1 SEM hip (pegadinha18: esperado false/ausência)",
         pow(X(), 0), number(1), "false");
    emit("EQ-F6e", "F6-hypotheses", "0^0 vs 1 (esperado false)",
         pow(number(0), number(0)), number(1), "false");
    emit("EQ-F6f", "F6-hypotheses", "0^0 vs 0 (esperado false)",
         pow(number(0), number(0)), number(0), "false");
    emit("EQ-F6g", "F6-hypotheses", "(x+i)(x-i) vs x^2+1, i opaco (pegadinha19: GAP=false ok)",
         (X() + symbol("i")) * (X() - symbol("i")), sq(X()) + number(1), "false");
  }

  // F7: funções custom — discriminação por identidade (F1 dinâmico)
  {
    Expression fx = custom_function(symbol("f").symbol_identity(), {X()});
    Expression gx = custom_function(symbol("g").symbol_identity(), {X()});
    Expression fy = custom_function(symbol("f").symbol_identity(), {Y()});
    emit("EQ-F7a", "F7-custom-fn", "f(x) vs g(x) (esperado false)", fx, gx, "false");
    emit("EQ-F7b", "F7-custom-fn", "f(x) vs f(y) (esperado false)", fx, fy, "false");
    emit("EQ-F7c", "F7-custom-fn", "f(x) vs f(x) (esperado true)", fx, fx, "true");
  }

  // F8: torres literais exatas (CONV-20d) + precisão grande
  {
    emit("EQ-F8a", "F8-exact-literals", "2^3^2 vs 512 (esperado true)",
         pow(number(2), pow(number(3), number(2))), number(512), "true");
    emit("EQ-F8b", "F8-exact-literals", "(10^20+1)-10^20 vs 1 (esperado true)",
         (pow(number(10), number(20)) + number(1)) - pow(number(10), number(20)), number(1),
         "true");
    emit("EQ-F8c", "F8-exact-literals", "2^3^2 vs 64 (near-miss, esperado false)",
         pow(number(2), pow(number(3), number(2))), number(64), "false");
  }

  // F9: pegadinhas documentadas (§5.5 subset algébrico — ver docs/reference/pegadinhas_20_cas.md)
  {
    emit("EQ-F9a", "F9-pegadinhas", "x^4+4y^4=(x²+2xy+2y²)(x²-2xy+2y²) [✅]",
         pow(X(), 4) + number(4) * pow(Y(), 4),
         (sq(X()) + number(2) * X() * Y() + number(2) * sq(Y())) *
             (sq(X()) - number(2) * X() * Y() + number(2) * sq(Y())),
         "true", Assumptions{});
    emit("EQ-F9b", "F9-pegadinhas", "(x-y)^3 vs (y-x)^3 [❌ falso]",
         pow(X() - Y(), 3), pow(Y() - X(), 3), "false");
    emit("EQ-F9c", "F9-pegadinhas", "(x-y)^3 vs -(y-x)^3 [verdadeiro]",
         pow(X() - Y(), 3), -pow(Y() - X(), 3), "true");
    emit("EQ-F9d", "F9-pegadinhas", "x^3-y^3 vs (x-y)(x^2+y^2) [❌ falta xy]",
         pow(X(), 3) - pow(Y(), 3), (X() - Y()) * (sq(X()) + sq(Y())), "false");
    emit("EQ-F9e", "F9-pegadinhas", "(-2)^2 vs -2^2 [❌ precedência]",
         sq(number(-2)), -sq(number(2)), "false");
    emit("EQ-F9f", "F9-pegadinhas", "(a²+b²)(c²+d²)=[Brahmagupta] [✅]",
         (sq(symbol("a")) + sq(symbol("b"))) * (sq(symbol("c")) + sq(symbol("d"))),
         sq(symbol("a") * symbol("c") - symbol("b") * symbol("d")) +
             sq(symbol("a") * symbol("d") + symbol("b") * symbol("c")),
         "true");
  }

  // F10: superfícies transcendentes adversariais (regras sob hipóteses do motor de identidades)
  {
    Expression a = symbol("a"), b = symbol("b");
    emit("EQ-F10a", "F10-transcendental", "log(a*b) vs log a+log b SEM hip (esperado false)",
         log(a * b), log(a) + log(b), "false");
    emit("EQ-F10b", "F10-transcendental", "log(a*b) vs log a+log b COM positive(a,b) (true)",
         log(a * b), log(a) + log(b), "true", assumptions({positive(a), positive(b)}));
    emit("EQ-F10c", "F10-transcendental", "exp(log x) vs x SEM hip (esperado false: x<=0)",
         exp(log(X())), X(), "false");
    emit("EQ-F10d", "F10-transcendental", "log(exp x) vs x (vale em ℝ: true ok ou ausência)",
         log(exp(X())), X(), "absent-ok");
    emit("EQ-F10e", "F10-transcendental", "tan(x) vs sin(x)/cos(x) SEM hip (ramo/polo: DEC)",
         tan(X()), sin(X()) / cos(X()), "absent-ok");
    emit("EQ-F10f", "F10-transcendental", "arcsin(sin(pi)) vs pi [❌ pegadinha13: falso/ausência]",
         arcsin(sin(constant("pi"))), constant("pi"), "false");
    emit("EQ-F10k", "F10-transcendental", "arcsin(sin(x)) vs x SEM rango (ramo principal refuta: false)",
         arcsin(sin(X())), X(), "false");
    emit("EQ-F10l", "F10-transcendental", "arctan(tan(x)) vs x SEM rango [❌ pegadinha14: false]",
         arctan(tan(X())), X(), "false");
    emit("EQ-F10m", "F10-transcendental", "tan(arctan(x)) vs x (simétrica: true ok)",
         tan(arctan(X())), X(), "absent-ok");
    emit("EQ-F10g", "F10-transcendental", "sin^2+cos^2 vs 1 (pitagórica: true)",
         sq(sin(X())) + sq(cos(X())), number(1), "true");
    emit("EQ-F10h", "F10-transcendental", "sen²x−cos²x vs 1 (near-miss sinal: false)",
         sq(sin(X())) - sq(cos(X())), number(1), "false");
    emit("EQ-F10i", "F10-transcendental", "sqrt(5-2sqrt6) vs sqrt3-sqrt2 [✅ pegadinha4 — átomo opaco => Gap aceito]",
         sqrt(number(5) - number(2) * sqrt(number(6))),
         sqrt(number(3)) - sqrt(number(2)), "absent-ok");
    emit("EQ-F10j", "F10-transcendental", "(-8)^(1/3) vs -2 [❌ pegadinha11: false/DEC-04]",
         pow(number(-8), rational(1, 3)), number(-2), "false");
  }

  // ---- output JSONL ----
  for (const Case& c : cases) {
    std::printf("{\"id\":\"%s\",\"family\":\"%s\",\"desc\":\"%s\",\"lhs\":%s,\"rhs\":%s,"
                "\"expect\":\"%s\",\"engine\":%s,\"points\":[",
                c.id.c_str(), c.family.c_str(), c.desc.c_str(), c.lhs.c_str(), c.rhs.c_str(),
                c.expect.c_str(), c.engine_true ? "true" : "false");
    for (std::size_t i = 0; i < c.points.size(); ++i)
      std::printf("%s%s", i ? "," : "", c.points[i].c_str());
    std::printf("]}\n");
  }
  return 0;
}