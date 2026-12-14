// int_probe.cpp — AUDITORIA-ATALHOS / FRENTE INTEGRAIS (worker shc-int) — REPORT ONLY.
// Worktree descartavel C:/dev/algebra-shc-int @ 467de06. Saída: uma linha JSON por caso.
// Familias:
//   FOLD-*  : fold_sum/fold_product DIRECTOS (calc_detail::fold_exact) — semeante (vi)
//   LR-*    : row_log_ratio vizinhanca        AT-* : row_atan vizinhanca
//   PC-*    : row_composite/derivative_pair/parts/ibp   PQ-* : parmetrica + condicoes F4
//   EX-*    : fusao de expoentes / torres / ramos       L8-* : parciais/divisao
//   DFN-*   : definidas (polos/PV/closure racional)     CL-* : orbita closure_antiderivative
//   ORC-*   : pines do oraculo (CAL-003 conditions tan)
// Campo "expect": C = deve fechar E sobreviver ao verificador numerico;
//                 A = ausencia honesta esperada; N = qualquer (auto-check se fechado).
#include "symmath/symmath.hpp"

#include "calc_detail.hpp"

#include <cstdio>
#include <string>
#include <vector>

using namespace symmath;

namespace {

Expression X() { return symbol("x"); }
Expression A() { return symbol("a"); }
Expression B() { return symbol("b"); }

std::string fn_name(FnKind k) {
  switch (k) {
    case FnKind::Sin: return "sin"; case FnKind::Cos: return "cos"; case FnKind::Tan: return "tan";
    case FnKind::ArcSin: return "arcsin"; case FnKind::ArcCos: return "arccos";
    case FnKind::ArcTan: return "arctan"; case FnKind::Erf: return "erf";
    case FnKind::Floor: return "floor"; case FnKind::Sign: return "sign";
    case FnKind::Sinh: return "sinh"; case FnKind::Cosh: return "cosh";
    case FnKind::Tanh: return "tanh"; case FnKind::Exp: return "exp";
    case FnKind::Log: return "log"; case FnKind::Gamma: return "gamma";
    case FnKind::Abs: return "abs"; case FnKind::BigO: return "bigO";
    default: return "?";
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

IntegrateOptions opts_clean() {
  IntegrateOptions o;
  o.constants = ConstantPolicy::None;
  return o;
}

}  // namespace

int main(int argc, char** argv) {
  (void)argc; (void)argv;
  const IntegrateOptions opt = opts_clean();
  auto emit = [](const std::string& json) { std::printf("%s\n", json.c_str()); };

  // ---------- lambdas de emissao ----------
  auto head = [&](const char* id, const char* family, const char* expect) {
    std::string j = "{\"id\":\""; j += id; j += "\",\"family\":\""; j += family;
    j += "\",\"expect\":\""; j += expect; j += "\"";
    return j;
  };

  // op=fold: chama calc_detail::fold_exact diretamente sobre a soma/produto dado.
  auto fold_case = [&](const std::string& base, const Expression& e) {
    emit(base + ",\"op\":\"fold\",\"f\":" + ser(e) +
         ",\"engine\":{\"value\":" + ser(calc_detail::fold_exact(e)) + "}}");
  };

  // op=integrate: primitiva indefinida (dominio padrao Complex; variant Real abaixo).
  auto integ_case = [&](const std::string& base, const Expression& f, const Expression& v,
                        const char* extra_kv = "") {
    const IntegrationResult r = integrate(f, v, opt);
    std::string j = base + ",\"op\":\"integrate\",\"f\":" + ser(f) + ",\"var\":" + ser(v);
    j += extra_kv;
    j += ",\"engine\":{\"status\":\"" + std::string(integration_status_name(r.status));
    j += "\",\"failure\":\"" + std::string(failure_kind_name(r.failure));
    j += "\",\"resolved\":" + std::string(r.resolved() ? "true" : "false");
    j += ",\"value\":" + (r.resolved() ? ser(r.value) : std::string("null"));
    j += ",\"ncond\":" + std::to_string(r.conditions.items().size());
    j += ",\"conditions\":\"" + esc(format(r.conditions)) + "\"}}";
    emit(j);
  };

  // op=definite: FTC com bordas racionais.
  auto def_case = [&](const std::string& base, const Expression& f,
                      long long an, long long ad, long long bn, long long bd) {
    const IteratedRange range{X(), rational(an, ad), rational(bn, bd)};
    const IntegrationResult r = integrate_definite(f, range, opt);
    std::string j = base + ",\"op\":\"definite\",\"f\":" + ser(f);
    j += ",\"range\":[[" + std::to_string(an) + "," + std::to_string(ad) + "],[" +
         std::to_string(bn) + "," + std::to_string(bd) + "]]";
    j += ",\"engine\":{\"status\":\"" + std::string(integration_status_name(r.status));
    j += "\",\"failure\":\"" + std::string(failure_kind_name(r.failure));
    j += "\",\"value\":" + (r.resolved() ? ser(r.value) : std::string("null"));
    j += ",\"conditions\":\"" + esc(format(r.conditions)) + "\"}}";
    emit(j);
  };

  const Expression x = X();
  const Expression sqx = pow(x, number(2));
  const Expression rt = rational(1, 2);

  // ================= FOLD — semeante (vi): regra geral ou tabela implicita? =================
  fold_case(head("FL-01-2x+3x", "FOLD-like-terms", "C"), number(2) * x + number(3) * x);
  fold_case(head("FL-02-x+(x+1)", "FOLD-like-terms", "C"), x + (x + number(1)));
  fold_case(head("FL-03-x+-x", "FOLD-like-terms", "C"), x + (-x));
  fold_case(head("FL-04-x2+x2", "FOLD-like-terms", "C"), sqx + sqx);
  fold_case(head("FL-05-sqrtx+sqrtx", "FOLD-like-terms", "C"), pow(x, rt) + pow(x, rt));
  fold_case(head("FL-06-sinx+sinx", "FOLD-transcendent", "C"), sin(x) + sin(x));
  fold_case(head("FL-07-expx+expx", "FOLD-transcendent", "C"), exp(x) + exp(x));
  fold_case(head("FL-08-tanx+tanx", "FOLD-transcendent", "C"), tan(x) + tan(x));
  fold_case(head("FL-09-logx+logx", "FOLD-transcendent", "C"), log(x) + log(x));
  fold_case(head("FL-10-O2+O2", "FOLD-residual", "C"), big_o(sqx, 2) + big_o(sqx, 2));
  fold_case(head("FL-11-Ox+O2", "FOLD-residual", "N"), big_o(x, 1) + big_o(sqx, 2));
  fold_case(head("FL-12-ax+bx-symbolic", "FOLD-parametric", "C"), A() * x + B() * x);
  fold_case(head("FL-13-3sqrt+sqrt", "FOLD-like-terms", "N"), number(3) * pow(x, rt) + pow(x, rt));
  fold_case(head("FL-14-x*x^-1", "FOLD-product-laws", "C"), x * pow(x, number(-1)));
  fold_case(head("FL-15-sqrtx*x^-1", "FOLD-product-laws", "C"), pow(x, rt) * pow(x, number(-1)));
  fold_case(head("FL-16-expx*e^-x", "FOLD-product-laws", "C"), exp(x) * exp(-x));
  fold_case(head("FL-17-x-x+sinx", "FOLD-mixed", "C"), x + (-x) + sin(x));
  fold_case(head("FL-18-(x+1)-(x+1)-dup", "FOLD-like-terms", "C"), (x + number(1)) + (x + number(1)));

  // ================= LR — row_log_ratio: f'/f = log(f) =====================================
  integ_case(head("LR-01-2x/(x2+1)", "LR-log-ratio", "C"),
             number(2) * x * pow(sqx + number(1), number(-1)), x);
  integ_case(head("LR-02-(2x+1)/(x2+x)", "LR-log-ratio", "C"),
             (number(2) * x + number(1)) * pow(sqx + x, number(-1)), x);
  integ_case(head("LR-03-(2x+3)/(x2+x)", "LR-log-ratio", "A"),
             (number(2) * x + number(3)) * pow(sqx + x, number(-1)), x);
  integ_case(head("LR-04-x/(x2+1)", "LR-log-ratio", "C"),
             x * pow(sqx + number(1), number(-1)), x);
  integ_case(head("LR-05-2ax/(x2+a2)", "LR-log-ratio-symbolic", "C"),
             number(2) * A() * x * pow(sqx + pow(A(), number(2)), number(-1)), x);
  integ_case(head("LR-06-(ax+b)/(x2+bx)", "LR-log-ratio-symbolic", "N"),
             (A() * x + B()) * pow(sqx + B() * x, number(-1)), x);
  integ_case(head("LR-07-(ax+b)/(x2+c)", "LR-log-ratio-symbolic", "N"),
             (A() * x + B()) * pow(sqx + A(), number(-1)), x);
  integ_case(head("LR-08-3x2/(x3+1)", "LR-log-ratio", "C"),
             number(3) * sqx * pow(pow(x, number(3)) + number(1), number(-1)), x);
  integ_case(head("LR-09-(x2+x)/(x2+x)^2", "LR-log-ratio-L8", "N"),
             (sqx + x) * pow(sqx + x, number(-2)), x);
  integ_case(head("LR-10-2x/(x2+1)^2", "LR-log-ratio-L8", "N"),
             number(2) * x * pow(sqx + number(1), number(-2)), x);

  // ================= AT — row_atan: A+B u^2 com sqrt(B/A) racional ==========================
  integ_case(head("AT-01-1/(9+x2)", "AT-atan-family", "C"),
             pow(number(9) + sqx, number(-1)), x);
  integ_case(head("AT-02-1/(1+2x2)", "AT-atan-family", "A"),
             pow(number(1) + number(2) * sqx, number(-1)), x);   // sqrt(2) irracional
  integ_case(head("AT-03-1/(4+9x2)", "AT-atan-family", "C"),
             pow(number(4) + number(9) * sqx, number(-1)), x);
  integ_case(head("AT-04-5/(1+x2)", "AT-atan-family", "C"),
             number(5) * pow(sqx + number(1), number(-1)), x);
  integ_case(head("AT-05-1/(1+x2)-ctrl", "AT-atan-family", "C"),
             pow(sqx + number(1), number(-1)), x);
  integ_case(head("AT-06-1/(a2+x2)", "AT-atan-family-symbolic", "A"),
             pow(pow(A(), number(2)) + sqx, number(-1)), x);
  integ_case(head("AT-07-1/(x2-4)", "AT-atan-family-parciais", "C"),
             pow(sqx + number(-4), number(-1)), x);
  integ_case(head("AT-08-(x+1)/(1+x2)", "AT-atan-family", "N"),
             (x + number(1)) * pow(sqx + number(1), number(-1)), x);
  integ_case(head("AT-09-1/(2+3x2)", "AT-atan-family", "A"),
             pow(number(2) + number(3) * sqx, number(-1)), x);   // sqrt(3/2) irracional
  integ_case(head("AT-10-1/((2x+1)^2+4)", "AT-atan-family-affine", "C"),
             pow(pow(number(2) * x + number(1), number(2)) + number(4), number(-1)), x);
  integ_case(head("AT-11-1/(1-x2)", "AT-atan-family-parciais", "C"),
             pow(number(1) - sqx, number(-1)), x);

  // ================= PC — composite u-sub / derivative-pair / partes / ibp ===================
  integ_case(head("PC-01-2x*cos(x2)", "PC-usub", "C"),
             number(2) * x * cos(sqx), x);
  integ_case(head("PC-02-x*cos(x2)", "PC-usub", "C"), x * cos(sqx), x);
  integ_case(head("PC-03-2x*exp(x2)", "PC-usub", "C"), number(2) * x * exp(sqx), x);
  integ_case(head("PC-04-(2x+2)*sin(x2+2x)", "PC-usub", "C"),
             (number(2) * x + number(2)) * sin(sqx + number(2) * x), x);
  integ_case(head("PC-05-(x+x)*sin(x2)-sem-simplify", "PC-usub", "C"),
             (x + x) * sin(sqx), x);
  integ_case(head("PC-06-x*(x2+1)^1/2", "PC-usub-pow-kernel", "C"),
             x * pow(sqx + number(1), rt), x);
  integ_case(head("PC-07-2x*sin(x3)", "PC-usub", "A"),
             number(2) * x * sin(pow(x, number(3))), x);
  integ_case(head("PC-08-exp(x2)-nao-elementar", "PC-usub", "A"), exp(sqx), x);
  integ_case(head("PC-09-sinx*cosx-par", "PC-deriv-pair", "C"), sin(x) * cos(x), x);
  integ_case(head("PC-10-sinhx*coshx-par", "PC-deriv-pair", "C"),
             make_fn(FnKind::Sinh, {x}) * make_fn(FnKind::Cosh, {x}), x);
  integ_case(head("PC-11-x*tanx-partes-falha", "PC-parts", "A"), x * tan(x), x);
  integ_case(head("PC-12-x*expx-partes", "PC-parts", "C"), x * exp(x), x);
  integ_case(head("PC-13-x*logx-partes", "PC-parts", "C"), x * log(x), x);
  integ_case(head("PC-14-logx2-ibp-alone", "PC-ibp-alone", "C"), pow(log(x), number(2)), x);
  integ_case(head("PC-15-arcsinx-ibp-alone", "PC-ibp-alone", "C"),
             make_fn(FnKind::ArcSin, {x}), x);

  // ================= PQ — parametrica + condicoes F4 ========================================
  integ_case(head("PQ-01-1/(x2+a2)", "PQ-parametric", "N"),
             pow(sqx + pow(A(), number(2)), number(-1)), x);
  integ_case(head("PQ-02-x/(x2-a2)", "PQ-parametric", "N"),
             x * pow(sqx + (-1) * pow(A(), number(2)), number(-1)), x);
  integ_case(head("PQ-03-1/(x2+2x+1)-raiz-dupla-Q", "PQ-parametric", "C"),
             pow(sqx + number(2) * x + number(1), number(-1)), x);
  integ_case(head("PQ-04-ax/(x2-ax)", "PQ-parametric", "N"),
             A() * x * pow(sqx - A() * x, number(-1)), x);
  integ_case(head("PQ-05-1/((x-a)(x-b))", "PQ-parametric", "N"),
             pow((x - A()) * (x - B()), number(-1)), x);
  integ_case(head("PQ-06-1/(x3-a3)", "PQ-parametric", "A"),
             pow(pow(x, number(3)) - pow(A(), number(3)), number(-1)), x);

  // ================= EX — fusao de expoentes / torres / ramos ===============================
  integ_case(head("EX-01-x^{1/2}*x^-1", "EX-power-fusion", "C"),
             pow(x, rt) * pow(x, number(-1)), x, ",\"domain_hint\":\"positive\"");
  integ_case(head("EX-02-expx*e^-x", "EX-power-fusion", "C"), exp(x) * exp(-x), x);
  integ_case(head("EX-03-(x2)^{1/2}/x", "EX-power-fusion", "N"),
             pow(sqx, rt) * pow(x, number(-1)), x, ",\"domain_hint\":\"positive\"");
  integ_case(head("EX-04-x*x^-1", "EX-power-fusion", "C"), x * pow(x, number(-1)), x);
  integ_case(head("EX-05-(x^{1/2})^2-tower", "EX-tower", "C"),
             pow(pow(x, rt), number(2)), x, ",\"domain_hint\":\"positive\"");
  integ_case(head("EX-06-(x^2)^{1/2}-tower-raiz", "EX-tower", "N"),
             pow(sqx, rt), x, ",\"domain_hint\":\"positive\"");
  integ_case(head("EX-07-((x+1)^{1/2})^2", "EX-tower", "C"),
             pow(pow(x + number(1), rt), number(2)), x, ",\"domain_hint\":\"above-minus1\"");

  // ================= L8/L9 — parciais e divisao =============================================
  integ_case(head("L8-01-1/((x-1)(x-2)(x-3))", "L8-partial-fractions", "C"),
             pow((x - number(1)) * (x - number(2)) * (x - number(3)), number(-1)), x);
  integ_case(head("L8-02-1/((x-1)^2(x-2))", "L8-partial-fractions-mult", "C"),
             pow(pow(x - number(1), number(2)) * (x - number(2)), number(-1)), x);
  integ_case(head("L8-03-1/((x-1)(x2+x+1))", "L8-partial-fractions", "A"),
             pow((x - number(1)) * (sqx + x + number(1)), number(-1)), x);
  integ_case(head("L8-04-1/(x4-1)", "L8-partial-fractions-full", "C"),
             pow(pow(x, number(4)) - number(1), number(-1)), x);
  integ_case(head("L8-05-(x3+1)/x2-improper", "L9-division", "C"),
             (pow(x, number(3)) + number(1)) * pow(sqx, number(-1)), x);
  integ_case(head("L8-06-x2/(x+1)-improper", "L9-division", "C"),
             sqx * pow(x + number(1), number(-1)), x);
  integ_case(head("L8-07-1/(x2-x-2)", "L8-partial-fractions", "C"),
             pow(sqx - x - number(2), number(-1)), x);
  integ_case(head("L8-08-2x/(x2-1)^2", "L8-partial-fractions-mult", "N"),
             number(2) * x * pow(sqx - number(1), number(-2)), x);
  integ_case(head("L8-09-1/(x2+4x+5)", "L8-completa-quadrado", "N"),
             pow(sqx + number(4) * x + number(5), number(-1)), x);

  // ================= CL — orbita closure (coeficientes indeterminados) ======================
  integ_case(head("CL-01-x*expx-closure", "CL-orbit", "C"), x * exp(x), x);
  integ_case(head("CL-02-expx*sinx-closure", "CL-orbit", "C"), exp(x) * sin(x), x);
  integ_case(head("CL-03-x*sinx", "CL-orbit-vs-parts", "C"), x * sin(x), x);
  integ_case(head("CL-04-e^{2x}*sin(3x)", "CL-orbit", "C"), exp(number(2) * x) * sin(number(3) * x), x);
  integ_case(head("CL-05-x2*expx", "CL-orbit", "C"), pow(x, number(2)) * exp(x), x);
  integ_case(head("CL-06-expx+e^{2x}-soma", "CL-orbit-sum", "C"),
             exp(x) + exp(number(2) * x), x);

  // ================= DFN — definidas: polos / PV / fronteira racional =======================
  def_case(head("DFN-01-x^-2[-1,1]-DIVERGENT", "DFN-poles", "A"), pow(x, number(-2)), -1, 1, 1, 1);
  def_case(head("DFN-02-x^-1[-1,1]-PV0", "DFN-pv", "N"), pow(x, number(-1)), -1, 1, 1, 1);
  def_case(head("DFN-03-x^-1[1,2]", "DFN-frontier", "N"), pow(x, number(-1)), 1, 1, 2, 1);
  def_case(head("DFN-04-x^-2[1,2]-ctrl", "DFN-frontier", "C"), pow(x, number(-2)), 1, 1, 2, 1);
  def_case(head("DFN-05-sqrtx[0,1]", "DFN-frontier", "C"), sqrt(x), 0, 1, 1, 1);
  def_case(head("DFN-06-x[0,2]-ctrl", "DFN-frontier", "C"), x, 0, 1, 2, 1);
  def_case(head("DFN-07-1/(x^2-1)[0,1/2]", "DFN-frontier", "N"),
             pow(sqx - number(1), number(-1)), 0, 1, 1, 2);
  def_case(head("DFN-08-x^-2[1,1]-borda-polo", "DFN-poles", "A"), pow(x, number(-2)), 1, 1, 1, 1);
  def_case(head("DFN-09-3/(x-2)^2[0,1]-ordem2-interior?", "DFN-poles", "N"),
             number(3) * pow(x - number(2), number(-2)), 0, 1, 1, 1);
  def_case(head("DFN-10-2/(2x-2)[-1,1]-polo-borda-PV?", "DFN-pv", "N"),
             number(2) * pow(number(2) * x - number(2), number(-1)), -1, 1, 1, 1);

  // ================= ORC — pines do oraculo / conditions (CAL-003 / DEC-11A) ===============
  {
    IntegrateOptions real_opt = opts_clean();
    real_opt.domain = AntiderivativeDomain::Real;
    const IntegrationResult r = integrate(tan(x), x, real_opt);
    std::string j = head("ORC-01-tan-Real", "ORC-conditions", "C");
    j += ",\"op\":\"integrate\",\"f\":" + ser(tan(x)) + ",\"domain\":\"Real\"";
    j += ",\"engine\":{\"status\":\"" + std::string(integration_status_name(r.status));
    j += "\",\"value\":" + (r.resolved() ? ser(r.value) : std::string("null"));
    j += ",\"ncond\":" + std::to_string(r.conditions.items().size());
    j += ",\"conditions\":\"" + esc(format(r.conditions)) + "\"}}";
    emit(j);
  }
  {
    const IntegrationResult r = integrate(make_fn(FnKind::Log, {sin(x)}), x, opt);
    std::string j = head("ORC-02-log-sin", "ORC-conditions", "N");
    j += ",\"op\":\"integrate\",\"f\":" + ser(make_fn(FnKind::Log, {sin(x)}));
    j += ",\"engine\":{\"status\":\"" + std::string(integration_status_name(r.status));
    j += "\",\"value\":" + (r.resolved() ? ser(r.value) : std::string("null"));
    j += ",\"ncond\":" + std::to_string(r.conditions.items().size());
    j += ",\"conditions\":\"" + esc(format(r.conditions)) + "\"}}";
    emit(j);
  }

  return 0;
}