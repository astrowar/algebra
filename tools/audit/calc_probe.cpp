// calc_probe.cpp — Fase B dinâmica da área CALCULUS (integração + derivadas) e confirmations
// H01–H12 da Fase A estática (docs/audit/phaseA_calculus.md). Report-only.
// Saída: uma linha JSON por caso. O verificador independiente (verify_calculus.py) re-deriva.
// Serializador PRÓPRIO (compatível com o esquema de tools/audit/eq_probe.cpp).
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

std::string fn_name(FnKind k) {
  switch (k) {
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
                                    : fn_name(e.fn_kind()));
    case NodeType::Extended:
      return "[\"ext\",\"" + std::string(extended_kind_name(extended_kind_of(e))) + "\"]";
    default: return "[\"other\"]";
  }
}

std::string esc(const std::string& s) {
  std::string out;
  for (char c : s) {
    if (c == '"' || c == '\\') out += '\\';
    out += c;
  }
  return out;
}

struct Out {
  std::string id, family;
  std::vector<std::pair<std::string, std::string>> kv;  // campos extra serializados como string crua
};

IntegrateOptions opts_clean() {
  IntegrateOptions o;
  o.constants = ConstantPolicy::None;   // sem +C poluindo a evidência
  return o;
}

void unused_placeholder() {}

}  // namespace

int main(int argc, char** argv) {
  rng.seed(argc > 1 ? std::stoull(argv[1]) : 4242ULL);
  const IntegrateOptions opt = opts_clean();

  auto emit_case = [&](const std::string& json) { std::printf("%s\n", json.c_str()); };

  // ---------- helpers de impressão por tipo ----------
  auto integ_json = [&](const char* id, const char* family, const Expression& f,
                        const Expression& v) {
    const IntegrationResult r = integrate(f, v, opt);
    std::string j = "{\"id\":\""; j += id; j += "\",\"family\":\""; j += family;
    j += "\",\"op\":\"integrate\",\"f\":" + ser(f) + ",\"var\":" + ser(v);
    j += ",\"engine\":{\"status\":\"" + std::string(integration_status_name(r.status));
    j += "\",\"failure\":\"" + std::string(failure_kind_name(r.failure));
    j += "\",\"resolved\":" + std::string(r.resolved() ? "true" : "false");
    j += ",\"value\":" + (r.resolved() ? ser(r.value) : std::string("null"));
    j += ",\"ncond\":" + std::to_string(r.conditions.items().size());
    j += ",\"conditions\":\"" + esc(format(r.conditions)) + "\"}}";
    emit_case(j);
  };

  auto definite_json = [&](const char* id, const char* family, const Expression& f,
                           long long a_num, long long a_den, long long b_num, long long b_den) {
    const IteratedRange range{X(), rational(a_num, a_den), rational(b_num, b_den)};
    const IntegrationResult r = integrate_definite(f, range, opt);
    std::string j = "{\"id\":\""; j += id; j += "\",\"family\":\""; j += family;
    j += "\",\"op\":\"definite\",\"f\":" + ser(f);
    j += ",\"range\":[[" + std::to_string(a_num) + "," + std::to_string(a_den) + "],[" +
         std::to_string(b_num) + "," + std::to_string(b_den) + "]]";
    j += ",\"engine\":{\"status\":\"" + std::string(integration_status_name(r.status));
    j += "\",\"failure\":\"" + std::string(failure_kind_name(r.failure));
    j += "\",\"value\":" + (r.resolved() ? ser(r.value) : std::string("null"));
    j += ",\"ncond\":" + std::to_string(r.conditions.items().size()) + ",\"conditions\":\"" +
         esc(format(r.conditions)) + "\"}}";
    emit_case(j);
  };

  auto limit_json = [&](const char* id, const char* family, const Expression& f,
                        DirectionKind dir, const Expression& target = number(0)) {
    const LimitResult r = limit(f, limit_point(X(), target, Direction{dir}));
    std::string j = "{\"id\":\""; j += id; j += "\",\"family\":\""; j += family;
    j += "\",\"op\":\"limit\",\"f\":" + ser(f) + ",\"point\":" + ser(target) + ",\"direction\":\"" +
         std::string(direction_kind_name(dir));
    j += "\",\"engine\":{\"status\":\"" + std::string(limit_status_name(r.status));
    j += "\",\"failure\":\"" + std::string(failure_kind_name(r.failure));
    j += "\",\"value\":" + (r.value.is_null() ? std::string("null") : ser(r.value));
    j += ",\"ncond\":" + std::to_string(r.conditions.items().size()) + "}}";
    emit_case(j);
  };

  auto diff_json = [&](const char* id, const char* family, const Expression& f,
                       const Assumptions& hyp = {}) {
    std::optional<Expression> d;
    std::string err;
    d = differentiate(f, X(), hyp);
    std::string j = "{\"id\":\""; j += id; j += "\",\"family\":\""; j += family;
    j += "\",\"op\":\"diff\",\"f\":" + ser(f);
    j += ",\"engine\":{\"value\":" + (d && !d->is_null() ? ser(*d) : std::string("null")) + "}}";
    emit_case(j);
  };

  // ================= H01 — FTC atravessando polo interior =================
  {
    Expression xinv2 = pow(X(), number(-2));
    Expression xinv4 = pow(X(), number(-4));
    Expression xinv1 = pow(X(), number(-1));
    Expression xinv3 = pow(X(), number(-3));
    Expression pole2 = (number(2) * X() + number(3)) * pow(X() - number(1), number(-2));
    definite_json("CAL-H01-x^-2[-1,1]", "H01-ftc-interior-pole", xinv2, -1, 1, 1, 1);
    definite_json("CAL-H01-x^-4[-1,1]", "H01-ftc-interior-pole", xinv4, -1, 1, 1, 1);
    definite_json("CAL-H01-(2x+3)/(x-1)^2[0,2]", "H01-ftc-interior-pole", pole2, 0, 1, 2, 1);
    definite_json("CAL-H01-x^-1[-1,1]-impar", "H01-ftc-interior-pole", xinv1, -1, 1, 1, 1);
    definite_json("CAL-H01-x^-3[-1,1]-impar", "H01-ftc-interior-pole", xinv3, -1, 1, 1, 1);
    // controles limpos
    definite_json("CAL-H01-ctrl-x^2[-1,2]", "H01-controls", sq(X()), -1, 1, 2, 1);
    definite_json("CAL-H01-ctrl-x^-2[1,2]", "H01-controls", xinv2, 1, 1, 2, 1);
    definite_json("CAL-H01-ctrl-sqrtx[0,1]", "H01-controls", sqrt(X()), 0, 1, 1, 1);
  }

  // ================= H02 — limites bilaterais de domínio-unilateral =================
  limit_json("CAL-H02-sqrt-TwoSided", "H02-limit-domain-side", sqrt(X()), DirectionKind::TwoSided);
  limit_json("CAL-H02-x23-TwoSided-legit", "H02-limit-domain-side",
             pow(X(), rational(2, 3)), DirectionKind::TwoSided);
  limit_json("CAL-H02-sqrt-FromAbove-legit", "H02-limit-domain-side",
             sqrt(X()), DirectionKind::FromAbove);
  limit_json("CAL-H02-sqrt-FromBelow", "H02-limit-domain-side",
             sqrt(X()), DirectionKind::FromBelow);
  // H10 — paridade de polos laterais (confirmatórios)
  limit_json("CAL-H10-1/x-above", "H10-lateral-parity", pow(X(), number(-1)), DirectionKind::FromAbove);
  limit_json("CAL-H10-1/x-below", "H10-lateral-parity", pow(X(), number(-1)), DirectionKind::FromBelow);
  limit_json("CAL-H10-1/x-two", "H10-lateral-parity", pow(X(), number(-1)), DirectionKind::TwoSided);
  limit_json("CAL-H10-1/x2-two", "H10-lateral-parity", pow(X(), number(-2)), DirectionKind::TwoSided);
  limit_json("CAL-H10-1/x3-below", "H10-lateral-parity", pow(X(), number(-3)), DirectionKind::FromBelow);
  limit_json("CAL-H10-(x2-1)/(x-1)-at0-legit", "H10-lateral-parity",
             (sq(X()) - number(1)) / (X() - number(1)), DirectionKind::TwoSided, number(0));
  limit_json("CAL-H10-(x2-1)/(x-1)-at1=2", "H10-lateral-parity",
             (sq(X()) - number(1)) / (X() - number(1)), DirectionKind::TwoSided, number(1));
  limit_json("CAL-H10-x/(x2-1)-at1-pole-impar", "H10-lateral-parity",
             X() / (sq(X()) - number(1)), DirectionKind::FromAbove, number(1));
  limit_json("CAL-H10-x/(x2-1)-at1-two=DNE", "H10-lateral-parity",
             X() / (sq(X()) - number(1)), DirectionKind::TwoSided, number(1));
  limit_json("CAL-H10-1/(x-1)^2-at1-two=+inf", "H10-lateral-parity",
             pow(X() - number(1), number(-2)), DirectionKind::TwoSided, number(1));
  limit_json("CAL-H10-abs/x-two=DNE", "H10-lateral-parity", abs(X()) / X(), DirectionKind::TwoSided);

  // ================= H03 — condições de domínio não-Pow =================
  {
    IntegrateOptions real_opt = opts_clean();
    real_opt.domain = AntiderivativeDomain::Real;
    auto real_integ = [&](const char* id, const Expression& f) {
      const IntegrationResult r = integrate(f, X(), real_opt);
      std::string j = "{\"id\":\""; j += id; j += "\",\"family\":\"H03-domain-conditions\"";
      j += ",\"op\":\"integrate\",\"f\":" + ser(f) + ",\"domain\":\"Real\"";
      j += ",\"engine\":{\"status\":\"" + std::string(integration_status_name(r.status));
      j += "\",\"failure\":\"" + std::string(failure_kind_name(r.failure));
      j += "\",\"value\":" + (r.resolved() ? ser(r.value) : std::string("null"));
      j += ",\"ncond\":" + std::to_string(r.conditions.items().size());
      j += ",\"conditions\":\"" + esc(format(r.conditions)) + "\"}}";
      emit_case(j);
    };
    real_integ("CAL-H03-tan", tan(X()));
    real_integ("CAL-H03-1/x", pow(X(), number(-1)));
    real_integ("CAL-H03-1/(x-2)", pow(X() - number(2), number(-1)));
    real_integ("CAL-H03-log-sin", log(sin(X())));
    real_integ("CAL-H03-1/(x-1)^2", pow(X() - number(1), number(-2)));
  }

  // ================= H04 — oráculo radical sem hipótese de sinal =================
  {
    // ∫ x·(x²)^{-1/2} dx — antiderivada real é |x|; se publicar x, dá errado em x<0.
    Expression f1 = X() * pow(sq(X()), rational(-1, 2));
    integ_json("CAL-H04-x*(x^2)^-1/2", "H04-radical-sign", f1, X());
    // ∫ sqrt(x²) dx — real é x·|x|/2; se publicar x²/2, dá errado em x<0.
    integ_json("CAL-H04-sqrt(x^2)", "H04-radical-sign", sqrt(sq(X())), X());
    // controle legítimo: ∫ sqrt(x) dx = (2/3)x^{3/2} só p/ x>=0 (domínio declarado implícito)
    integ_json("CAL-H04-sqrt-x-legit", "H04-radical-sign", sqrt(X()), X());
  }

  // ================= H05/H06/H07 — mapas de ausência =================
  {
    integ_json("CAL-H05-1/sqrt(2x^2+1)", "H05-sqrt-quadratic-absence",
               pow(number(2) * sq(X()) + number(1), rational(-1, 2)), X());
    integ_json("CAL-H05-1/sqrt(x^2+2)", "H05-sqrt-quadratic-absence",
               pow(sq(X()) + number(2), rational(-1, 2)), X());
    integ_json("CAL-H05-1/sqrt(3-x^2)", "H05-sqrt-quadratic-absence",
               pow(number(3) - sq(X()), rational(-1, 2)), X());
    integ_json("CAL-H06-1/(1+2x^2)", "H06-atan-gates", pow(number(1) + number(2) * sq(X()), number(-1)), X());
    integ_json("CAL-H06-1/(1-x^2)", "H06-atan-gates", pow(number(1) - sq(X()), number(-1)), X());
    integ_json("CAL-H06-(x+1)/(x^2+1)", "H06-atan-gates",
               (X() + number(1)) * pow(sq(X()) + number(1), number(-1)), X());
    integ_json("CAL-H07-partial-(x-1)(x^2+x+1)", "H07-partial-all-or-nothing",
               pow((X() - number(1)) * (sq(X()) + X() + number(1)), number(-1)), X());
    integ_json("CAL-H07-partial-(x-1)(x-2)(x-3)", "H07-full-linear",
               pow((X() - number(1)) * (X() - number(2)) * (X() - number(3)), number(-1)), X());
  }

  // ================= G1 — polinômios aleatórios (esperado exato conhecido) ====
  for (int i = 0; i < 40; ++i) {
    int deg = static_cast<int>(rand_int(2, 5));
    Expression p;
    for (int t = 0; t <= deg; ++t) {
      long long c = rand_int(-5, 5);
      if (c == 0) continue;
      p = p.is_null() ? (t == 0 ? number(c) : number(c) * pow(X(), t))
                      : p + number(c) * pow(X(), t);
    }
    if (p.is_null()) p = number(3);
    integ_json(("CAL-G1-" + std::to_string(i)).c_str(), "G1-polynomial", p, X());
  }

  // ================= G2 — f'/f log-form =====================================
  for (int i = 0; i < 30; ++i) {
    // q aleatório com q(0)>0; integrando q'/q deve fechar log-form
    Expression q;
    int deg = static_cast<int>(rand_int(1, 3));
    for (int t = 1; t <= deg; ++t) q = q.is_null() ? number(rand_int(1, 4)) * pow(X(), t)
                                                   : q + number(rand_int(1, 4)) * pow(X(), t);
    if (!q.is_null()) q = q + number(rand_int(1, 5));
    if (q.is_null()) q = X() + number(1);
    Expression dq = differentiate(q, X());
    integ_json(("CAL-G2-" + std::to_string(i)).c_str(), "G2-log-ratio",
               dq * pow(q, number(-1)), X());
  }

  // ================= G3 — composição u-sub construída =========================
  for (int i = 0; i < 30; ++i) {
    // g afim/quadrática aleatória; integrando = g'·K(g) para K ∈ {sin,cos,exp}
    long long a = rand_int(1, 4), b = rand_int(-5, 5);
    Expression g = number(a) * X() + number(b);
    Expression dg = differentiate(g, X());
    Expression k;
    if (rand_int(0, 1) == 0) k = sin(g); else k = cos(g);
    integ_json(("CAL-G3-" + std::to_string(i)).c_str(), "G3-composite-usub", dg * k, X());
  }

  // ================= G4 — parciais racionais próprios =========================
  for (int i = 0; i < 30; ++i) {
    // denominador produto de 2-3 fatores lineares com raízes inteiras distintas
    std::vector<long long> roots;
    while (roots.size() < 2 + rand_int(0, 1)) {
      long long r = rand_int(-4, 4);
      bool dup = false;
      for (long long q : roots) dup = dup || q == r;
      if (!dup) roots.push_back(r);
    }
    Expression den;
    for (long long r : roots) den = den.is_null() ? X() - number(r) : den * (X() - number(r));
    Expression num;
    int ndeg = static_cast<int>(roots.size()) - 1;
    for (int t = 0; t < ndeg; ++t) {
      long long c = rand_int(-3, 3);
      if (c) num = num.is_null() ? number(c) * pow(X(), t) : num + number(c) * pow(X(), t);
    }
    if (num.is_null()) num = number(1);
    integ_json(("CAL-G4-" + std::to_string(i)).c_str(), "G4-partial-fractions",
               num * pow(den, number(-1)), X());
  }

  // ================= DIFF — derivadas vs diferenças centrais =================
  for (int i = 0; i < 40; ++i) {
    // árvore aleatória simples: soma de termos c·x^n, sen/cos(ax+b), exp(ax), log-form racional
    Expression f;
    int nterms = static_cast<int>(rand_int(1, 4));
    for (int t = 0; t < nterms; ++t) {
      long long c = rand_int(-3, 3);
      int choice = static_cast<int>(rand_int(0, 3));
      Expression term;
      if (choice == 0) {
        term = number(c) * pow(X(), rand_int(0, 4));
      } else if (choice == 1) {
        term = number(c) * sin(number(rand_int(1, 3)) * X() + number(rand_int(-3, 3)));
      } else if (choice == 2) {
        term = number(c) * exp(number(rand_int(1, 3)) * X());
      } else {
        term = number(c) * pow(X() + number(rand_int(1, 3)), rand_int(2, 3));
      }
      f = f.is_null() ? term : f + term;
    }
    if (f.is_null()) f = sq(X());
    diff_json(("CAL-DIFF-" + std::to_string(i)).c_str(), "DIFF-random", f);
  }
  // casos-fixos de diff: cadeia/abs/narrow triggers
  diff_json("CAL-DIFF-abs-x-nokhip", "DIFF-fixed", abs(X()));
  diff_json("CAL-DIFF-abs-2x", "DIFF-fixed", abs(number(2) * X()));
  diff_json("CAL-DIFF-abs-x-nonzero", "DIFF-fixed", abs(X()),
            assumptions({nonzero(X())}));
  diff_json("CAL-DIFF-chain-sin-sq", "DIFF-fixed", sq(sin(number(3) * X())));
  diff_json("CAL-DIFF-quotient", "DIFF-fixed", number(1) / (X() + number(1)));
  diff_json("CAL-DIFF-power-fraction", "DIFF-fixed", pow(X(), rational(1, 2)));

  return 0;
}