// probe_shc_lim.cpp — auditoria SONORIDADE atalhos-de-limite (frente shc-lim).
// Report-only. Saída: uma linha JSON por caso (esquema de tools/audit/limit_probe.cpp).
// Famílias:
//   A  — vizinhança CPL-08 squeeze_sin_linear (sin(a·x)/w, fronteira sinal-negativo, atomos duplos...)
//   B  — vizinhança CPL-09 squeeze_exp_principal ((e^{ax}-e^{bx})/x, denominador negativo...)
//   C  — vizinhança CPL-10 difference_of_reciprocals (3 termos, escalares irracionais, ordem!=1...)
//   D  — gêmeos de ORDEM-DE-IF em finite_limit (precedência exact_continuity/cancel/CPL-08/09/10)
#include "symmath/symmath.hpp"

#include <cstdio>
#include <string>

using namespace symmath;

namespace {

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

Expression X() { return symbol("x"); }
Expression sq(const Expression& e) { return pow(e, static_cast<long long>(2)); }
Expression inv(const Expression& e) { return pow(e, number(-1)); }
Expression ex(const Expression& u) { return exp(u); }

void emit_case(const std::string& json) { std::printf("%s\n", json.c_str()); }

struct Expect { const char* verdict; const char* note; };  // só metadado p/ o verifier humano

void lim(const char* id, const char* family, const Expression& f,
         const Expression& target, DirectionKind dir) {
  const LimitResult r = limit(f, limit_point(X(), target, Direction{dir}));
  std::string j = "{\"id\":\""; j += id; j += "\",\"family\":\""; j += family;
  j += "\",\"op\":\"limit\",\"f\":" + ser(f) + ",\"point\":" + ser(target);
  j += ",\"direction\":\"" + std::string(direction_kind_name(dir));
  j += "\",\"engine\":{\"status\":\"" + std::string(limit_status_name(r.status));
  j += "\",\"failure\":\"" + std::string(failure_kind_name(r.failure));
  j += "\",\"value\":" + (r.value.is_null() ? std::string("null") : ser(r.value));
  j += ",\"ncond\":" + std::to_string(r.conditions.items().size()) + "}}";
  emit_case(j);
}

}  // namespace

int main() {
  using D = DirectionKind;

  // ================= FAMÍLIA A — vizinhança CPL-08 squeeze_sin_linear =====================
  // Controles que DISPARAM hoje (valor esperado certinho):
  lim("A01-sin2x/x@0=2", "A-cpl08", sin(number(2) * X()) / X(), number(0), D::TwoSided);
  lim("A02-sin5x/3x@0=5/3", "A-cpl08", sin(number(5) * X()) / (number(3) * X()), number(0), D::TwoSided);
  lim("A03-sin-x/x@0=-1", "A-cpl08", sin(number(-1) * X()) / X(), number(0), D::TwoSided);
  lim("A17-sin3x/7x@0=3/7", "A-cpl08", sin(number(3) * X()) / (number(7) * X()), number(0), D::TwoSided);
  lim("A18-sin7x/2x@0=7/2", "A-cpl08", sin(number(7) * X()) / (number(2) * X()), number(0), D::TwoSided);
  lim("A12-sin(x/2)/x@0=1/2", "A-cpl08", sin(X() / number(2)) / X(), number(0), D::TwoSided);
  lim("A19-sin(x/3)/x@0=1/3", "A-cpl08", sin(X() / number(3)) / X(), number(0), D::TwoSided);
  // Fronteira DECLARADA ausente (comentario ~l.411): denominador com sinal negativo:
  lim("A04-sinx/-3x@0=-1/3-fronteira", "A-cpl08-boundary", sin(X()) / (number(-3) * X()), number(0), D::TwoSided);
  lim("A05-sin2x/-x@0=-2-fronteira", "A-cpl08-boundary", sin(number(2) * X()) / (number(-1) * X()), number(0), D::TwoSided);
  // Vizinhanços estruturalmente próximos que técnica serie+lider cobriria:
  lim("A06-sinx/x2@0-two=DNE", "A-cpl08-hood", sin(X()) / sq(X()), number(0), D::TwoSided);
  lim("A06a-sinx/x2@0-above=+inf", "A-cpl08-hood", sin(X()) / sq(X()), number(0), D::FromAbove);
  lim("A06b-sinx/x2@0-below=-inf", "A-cpl08-hood", sin(X()) / sq(X()), number(0), D::FromBelow);
  lim("A07-sin2x/sin3x@0=2/3", "A-cpl08-hood", sin(number(2) * X()) / sin(number(3) * X()), number(0), D::TwoSided);
  lim("A08-sinx/sin2x@0=1/2", "A-cpl08-hood", sin(X()) / sin(number(2) * X()), number(0), D::TwoSided);
  lim("A09-tanx/x@0=1", "A-cpl08-hood", tan(X()) / X(), number(0), D::TwoSided);
  lim("A10-log1px/x@0=1", "A-cpl08-hood", log(number(1) + X()) / X(), number(0), D::TwoSided);
  lim("A11-sinx2/x@0=0", "A-cpl08-hood", sin(sq(X())) / X(), number(0), D::TwoSided);
  lim("A15-cosx/x@0-two=DNE", "A-cpl08-hood", cos(X()) / X(), number(0), D::TwoSided);
  lim("A15a-cosx/x@0-above=+inf", "A-cpl08-hood", cos(X()) / X(), number(0), D::FromAbove);
  lim("A21-(1-cosx)/x2@0=1/2", "A-cpl08-hood", (number(1) - cos(X())) / sq(X()), number(0), D::TwoSided);
  // Alvo != 0 onde structural_zero exige eval exato (ausencia honesta esperada):
  lim("A14-sin2x/x@2=sen(2)/2", "A-cpl08-target", sin(number(2) * X()) / X(), number(2), D::TwoSided);
  // Coeficiente simbolico (parametrico livre-da-var):
  lim("A13-sin(ax)/x@0=a-param", "A-cpl08-param", sin(symbol("a") * X()) / X(), number(0), D::TwoSided);
  // Forma 1^∞ simbolica:
  lim("A16-(1+z/x)^x@0-indet", "A-cpl08-hood",
      pow(number(1) + symbol("z") / X(), X()), number(0), D::TwoSided);

  // ================= FAMÍLIA B — vizinhança CPL-09 squeeze_exp_principal ===================
  // Controles que DISPARAM hoje:
  lim("B03-(e2x-1)/x@0=2", "B-cpl09", (ex(number(2) * X()) - number(1)) / X(), number(0), D::TwoSided);
  lim("B04-(ex-1)/2x@0=1/2", "B-cpl09", (ex(X()) - number(1)) / (number(2) * X()), number(0), D::TwoSided);
  lim("B12-(e-3x-1)/x@0=-3", "B-cpl09", (ex(number(-3) * X()) - number(1)) / X(), number(0), D::TwoSided);
  lim("B08-(e^{x/2}-1)/x@0=1/2", "B-cpl09", (ex(X() / number(2)) - number(1)) / X(), number(0), D::TwoSided);
  lim("B13-(e2x-1)/x@0-below=2", "B-cpl09", (ex(number(2) * X()) - number(1)) / X(), number(0), D::FromBelow);
  // CONTRASTO: denominador negativo no CPL-09 (CPL-08 declara essa fronteira ausente):
  lim("B05-(ex-1)/(-2x)@0=-1/2", "B-cpl09-boundary", (ex(X()) - number(1)) / (number(-2) * X()), number(0), D::TwoSided);
  // Vizinhanços que serie+lider cobriria:
  lim("B01-(e3x-1)/(ex-1)@0=3", "B-cpl09-hood",
      (ex(number(3) * X()) - number(1)) / (ex(X()) - number(1)), number(0), D::TwoSided);
  lim("B02-(e^{ax}-e^{bx})/x@0=a-b", "B-cpl09-hood",
      (ex(symbol("a") * X()) - ex(symbol("b") * X())) / X(), number(0), D::TwoSided);
  lim("B06-(e3x-1+x)/x@0=4-guard-ordem", "B-cpl09-hood",
      (ex(number(3) * X()) - number(1) + X()) / X(), number(0), D::TwoSided);
  lim("B07-ex/x@0-DNE-sem-cel", "B-cpl09-hood", ex(X()) / X(), number(0), D::TwoSided);
  lim("B10-(e2x-1)/x2@0-two=DNE", "B-cpl09-hood",
      (ex(number(2) * X()) - number(1)) / sq(X()), number(0), D::TwoSided);
  lim("B11-(e^{sin x}-1)/x@0=1-nao-monomio", "B-cpl09-hood",
      (ex(sin(X())) - number(1)) / X(), number(0), D::TwoSided);
  lim("B14-(ex-1-x)/x2@0=1/2", "B-cpl09-hood",
      (ex(X()) - number(1) - X()) / sq(X()), number(0), D::TwoSided);
  lim("B09-(e^{ax}-1)/x@0=a-param", "B-cpl09-param",
      (ex(symbol("a") * X()) - number(1)) / X(), number(0), D::TwoSided);

  // ================= FAMÍLIA C — vizinhança CPL-10 difference_of_reciprocals ===============
  // Controle que dispara (golden aritmético 1/(x−1) − 2/(x²−1) = 1/(x+1) → 1/2 @1):
  lim("C01-1/(x-1)-2/(x2-1)@1=1/2", "C-cpl10",
      inv(X() - number(1)) - number(2) * inv(sq(X()) - number(1)), number(1), D::TwoSided);
  // Firing curvatura≠0 novo zero duplo: 1/x − 1/(x+x²) = 1/(1+x) → 1 @0:
  lim("C10-1/x-1/(x+x2)@0=1", "C-cpl10",
      inv(X()) - inv(X() + sq(X())), number(0), D::TwoSided);
  // Identidade: 1/(x−1) + 1/(1−x) ≡ 0:
  lim("C07-1/(x-1)+1/(1-x)@1=0", "C-cpl10",
      inv(X() - number(1)) + inv(number(1) - X()), number(1), D::TwoSided);
  // Precedência documentada: M'(t)!=0 → recusa → rota racional responde (+∞ lateral):
  lim("C02-2/(x-1)-1/(2x-2)@1-above=+inf-preempcao", "C-cpl10-preempt",
      number(2) * inv(X() - number(1)) - inv(number(2) * X() - number(2)), number(1), D::FromAbove);
  lim("C09-3/(x-1)-6/(3x-3)@1-above=+inf-preempcao", "C-cpl10-preempt",
      number(3) * inv(X() - number(1)) - number(6) * inv(number(3) * X() - number(3)), number(1), D::FromAbove);
  // Vizinhanças da classe:
  lim("C03-3-reciprocos-comuns@1-two=DNE", "C-cpl10-hood",
      inv(X() - number(1)) + inv(number(2) * X() - number(2)) - inv(number(3) * X() - number(3)),
      number(1), D::TwoSided);
  lim("C04-sqrt2-formas@1=0-escalar-irrac", "C-cpl10-hood",
      sqrt(number(2)) * inv(X() - number(1))
          - number(2) * sqrt(number(2)) * inv(number(2) * X() - number(2)),
      number(1), D::TwoSided);
  lim("C05-1/(x-1)2+1/(x-1)@1-two=+inf-ordem2", "C-cpl10-hood",
      inv(sq(X() - number(1))) + inv(X() - number(1)), number(1), D::TwoSided);
  lim("C06-1/x2+1/x@0-two=+inf-slope-zero", "C-cpl10-hood",
      inv(sq(X())) + inv(X()), number(0), D::TwoSided);
  lim("C08-1/(x-1)-1/x@1-above=+inf-zeros-distintos", "C-cpl10-hood",
      inv(X() - number(1)) - inv(X()), number(1), D::FromAbove);

  // ================= FAMÍLIA D — gêmeos de ORDEM-DE-IF em finite_limit =====================
  // Gêmeo 1: mesmo limite 2@1 por formas diferentes (cancel gcd vs rota polos):
  lim("D01-(x2-1)/(x-1)@1=2-canon", "D-order-if",
      (sq(X()) - number(1)) / (X() - number(1)), number(1), D::TwoSided);
  lim("D01b-(x2-1)/(x-1)@1-expandido", "D-order-if",
      (sq(X()) - number(1)) * inv(X() - number(1)), number(1), D::TwoSided);
  // Gêmeo 2: x·sin(x)/x → cancel deve reduzir p/ sin(x)→0; sem a ordem certa viraria palpite:
  lim("D02-x*sinx/x@0=0-cancel", "D-order-if", X() * sin(X()) / X(), number(0), D::TwoSided);
  // Gêmeo 3: formas equivalentes do MESMO limite disparando CPL-08 em ordem diferente de fatores:
  lim("D03a-sin2x/x@0=2", "D-order-if", sin(number(2) * X()) / X(), number(0), D::TwoSided);
  lim("D03b-2sinx/x@0=2", "D-order-if", number(2) * sin(X()) / X(), number(0), D::TwoSided);
  lim("D03c-sin2x/(2x)@0=1", "D-order-if", sin(number(2) * X()) / (number(2) * X()), number(0), D::TwoSided);
  // Gêmeo 4: forma mista Sin×Exp sobre x — disjunção de tipos mata AMBAS as regras:
  lim("D04-sin2x*ex/x@0=2-misto", "D-order-if",
      sin(number(2) * X()) * ex(X()) / X(), number(0), D::TwoSided);
  // Gêmeo 5: par que tenta CPL-10 E rota racional ao mesmo tempo com guard falhando:
  lim("D05-2/(x-1)+1/(x-1)@1-above=+inf-merge", "D-order-if",
      number(2) * inv(X() - number(1)) + inv(X() - number(1)), number(1), D::FromAbove);

  return 0;
}