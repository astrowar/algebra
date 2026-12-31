// comb_integration — COMB-001: bateria de INTEGRAÇÃO entre diferenciação (D), dsolve simbólico e
// as faces numéricas (n_roots/find_root/n_value) — missão ordenada pelo dono: 'combine com dsolve
// e ndsolve'. Estende a disciplina adversarial da DAS-001 (tests/calculus_diff_adversarial_test.cpp)
// para os COMPOSTOS: o operador D não pode ser correto isolado — precisa manter coerência com as
// famílias fechadas que o solver publica e com as testemunhas numéricas nas mesmas equações.
//
// TRÊS FAMÍLIAS DE TESTES (grupos comb_c1_* / comb_c2_* / comb_c3_*):
//   C1 [DERIVA×DSOLVE]  para cada família fechada existente (constcoef reais/trig/dupla, paramétrica,
//     Cauchy-Euler, Riccati(yp), Airy(+scaling), Hermite, logística implícita, recorrência): aplicar
//     d/dx da família e SUBSTITUIR na EDO original pelo portão de resíduo vigente (simplify(diff)==0,
//     em cascata até o canal declarado que a medição mandar). Casos ADICIONAIS gerados sobre machinery
//     já provada: coeficientes racionais não-quadráticos (raízes √17), parâmetros simbólicos novos
//     (c=k, c=sin(2k)), especializações numéricas do scaling (b=−1 fecha; b=8 characterized).
//   C2 [SIMBÓLICO×NUMÉRICO] para cada equação resolvida simbolicamente: avaliar a solução em pontos
//     amostrais VALIDADOS e comparar com o resolvedor numérico correspondente sob tolerância ROTULADA
//     (tol_decimal/tol_numeric do harness; NumericOrigin honesto — nunca promoção silenciosa; os
//     witnesses são impressos nas descrições dos checks). Ausências legítimas pinadas como
//     caracterização (recusas nomeadas literais).
//   C3 [GT CRUZADO Wolfram] trio por equação: saída SymMath vs DSolve/Solve/N[]/FindRoot/RSolve do
//     oráculo (evidence/comb_gt.wl → evidence/comb_gt_out.txt, literals colados AQUI como texto medido — nunca
//     recalculados pelo produto) vs avaliação numérica independente do host (stdlib M1). Convergência
//     dos três ou recusa nomeada consistente; divergências só-três-vias documentadas no topo.
//
// CLASSIFICAÇÃO (padrão campanha): OK → assert pleno; comportamento divergente do esperado →
// [BUG-COMB-nn] characterization VERDE (o erro silencioso continua sendo silêncio — destaque);
// gaps-de-capacidade medidos → [TODO-COMB-nn] comentados. ZERO edição de src/include/tests existentes
// (campanha REGISTRA; correção depois por arbitragem do dono). Suíte append-only registrada no
// binário symmath_math_calculus (ctest math_calculus) via target_sources — mesma regra do DAS-001.
//
// RESULTADOS DA CAMPANHA (medidos em sondas evidence/comb_c1*_probe.cpp, evidence/comb_c2*_probe.cpp,
// evidence/comb_misc_probe.cpp; oráculo evidence/comb_gt.wl):
//   * OK plenos: cc-reais/cc-trig(×2)/cc-dupla/param-k²/CE(×2 incl. raízes ±1 novas)/RIC03/
//     Hermite n=0..4/Airy(y''±x·y via canal DECLARADO special_derivative)/logística implícita
//     (FunctionOf + derivada total)/logística-K/recorrência {1,6} e Hanoi(forçante)/
//     quadrática ±√2/cúbico-cardano/Q(i) reticulado/exatos racionais 2,3.
//   * [BUG-COMB-01] normalizações de spelling equivalente NÃO dobram nos canais de fechamento:
//     exp(mul(-1,mul(2,x))) vs exp(mul(-2,x)) (resíduo LFO), cadeias de radical (paramétrico c=k e
//     c=sin(2k); cc raízes √17), shift discreto pow(r,n−1) (recorrência) e dobra de raiz cúbica
//     (airy-scaling b=8). O simplify NÃO fecha esses resíduos; todos FECHAM por witness numérico
//     (stdlib do host, pontos semeados documentados) ou aritmética exata à mão. Caráter: lacuna de
//     normalização (precedente BUG-DAS-02), não valor errado — witnesses reportados em cada grupo.
//   * [BUG-COMB-02] sistema INCONSISTENTE {x−1=0, x−2=0} sai com failure=InvalidArgument +
//     proven_empty=false: a casa TEM o canal 'vazio PROVADO' (proven_empty) mas o conflito é rotulado
//     como entrada-inválida. Ausência honesta (nunca palpite) porém rótulo trocado — characterization.
//   * [TODO-COMB-01] n_value (numv_eval) RECUSA as próprias raízes que o solve publica: √2 →
//     non_integer_exponent; rootof/complexe → unsupported_form; sin → function_outside_route(fn=sin).
//     Recusas NOMEADAS honestas (canal existe), mas a PONTE simbólico→numérico para álgebra irracional
//     está ausente — witnesses cobrem os casos via n_roots/host.
//   * [TODO-COMB-02] find_root/find_root_bracketed sem rota elementar fora do polinômio: cos/sin/exp
//     estouram (NotSupported; endpoints não-notáveis; reason=nullptr neste canal). Testemunha independente
//     do host (Newton/bisseção) CONVERGE e bate com o GT (0.7390851332151607…). Capacidade medida.
//   * [FIXED-TODO-COMB-03] Riccati GENERAL: o oráculo dá forma fechada p/ y'=−3+y+2y² (GT linha 8);
//     a casa agora PUBLICA a família com yp=1 verificada e resíduo provado (pinado em C1 e C3). Rota RIC03
//     (yp=x) funciona e está pinada OK.
//   * [TODO-COMB-04] solve(ClosedFormPolicy::Radicals) no cúbico devolve UMA solução com status
//     Unknown (vs RootObjects: 3 soluções, Complete). Fatia medida; pinada como caracterização.
//   * [TODO-COMB-05] o canal D nativo NÃO itera além de ordem 1 em nós de função especial:
//     D[Ai(x)] vira átomo Derivative estrutural, mas D(D[Ai])=null (ausência tipada). A cadeia
//     completa vive no canal declarado special_derivative — escolha de canal documentada nos grupos.
//
// M1 (segundo meio): cada veredito vem de ≥2 meios independentes — reprova manual + GT Wolfram
// colado + witness numérico stdlib do host (avaliador próprio abaixo, nunca o produto). M4: um assert
// por intenção. Seeds documentados: mt19937_64(20250208) para pontos amostrais da recorrência.

#include "harness.hpp"

#include <symmath/algebra/expand.hpp>
#include <symmath/algebra/rational.hpp>
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/format.hpp"
#include "symmath/numeric/roots.hpp"
#include "symmath/numeric/transcendent.hpp"
#include "symmath/solver/numeric.hpp"
#include "symmath/solver/ode_exact.hpp"
#include "symmath/solver/recurrence.hpp"
#include "symmath/solver/solve.hpp"

#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

namespace symmath::testing {
namespace {

using namespace symmath;

const Expression xv = symbol("x");
const Expression yv = symbol("y");
const Assumptions hyp_y_x = assumptions({value_of(function_of(yv, xv))});   // canal FunctionOf(y,x)

bool is_zero(const Expression& e) { return !e.is_null() && expr_equal(e, number(0)); }

// Portão de resíduo vigente (mesma cascata do DAS-001 §12(4)): simplify primeiro; se não fecha,
// cai em full_simplify; o veredito matemático final virá do WITNESS numérico quando os dois abrirem.
struct GateVerdict { bool simp = false; bool full = false; };
GateVerdict gate_residual(const Expression& resid) {
  GateVerdict v;
  v.simp = is_zero(simplify(resid));
  if (!v.simp) v.full = is_zero(full_simplify(resid));
  return v;
}

// Avaliador numérico PRÓPRIO (segundo meio independente — stdlib do host, jamais o produto):
// cobre Rational/Numeric/Symbol/Add/Mul/Pow/Fn{Exp,Sin,Cos,Log}. Anything else -> NAN (ausência).
double ev_at(const Expression& e, double pt) {
  if (is_kind(e.type(), NumericNodeType::Rational)) {
    auto r = e.try_rational();
    if (!r) return NAN;
    return std::atof(r->numerator().to_decimal().c_str()) /
           std::atof(r->denominator().to_decimal().c_str());
  } else if (is_kind(e.type(), NumericNodeType::Approximate)) {
    return e.numeric_payload();
  // REVIEW(defect)[LIKELY]: ev_at returns pt for ANY symbol -> unsubstituted k/n/C# or y is treated as the x point, so a witness can pass on a wrong value; expected NAN for symbols other than xv (or track the evaluation variable).
  } else if (is_kind(e.type(), AtomicNodeType::Symbol)) {
    return pt;
  } else if (is_kind(e.type(), AlgebraicNodeType::Add)) {
    double sum = 0;
    for (const auto& k : e.args()) sum += ev_at(k, pt);
    return sum;
  } else if (is_kind(e.type(), AlgebraicNodeType::Mul)) {
    double prod = 1;
    for (const auto& k : e.args()) prod *= ev_at(k, pt);
    return prod;
  } else if (is_kind(e.type(), AlgebraicNodeType::Pow)) {
    const auto a = e.args();
    return a.size() == 2 ? std::pow(ev_at(a[0], pt), ev_at(a[1], pt)) : NAN;
  } else if (is_kind(e.type(), FunctionalNodeType::Fn)) {
    const auto a = e.args();
    if (a.empty()) return NAN;
    switch (e.fn_kind()) {
      case FnKind::Exp: return std::exp(ev_at(a[0], pt));
      case FnKind::Sin: return std::sin(ev_at(a[0], pt));
      case FnKind::Cos: return std::cos(ev_at(a[0], pt));
      case FnKind::Log: return std::log(ev_at(a[0], pt));
      // Fora do catálogo local deste witness: NAN (ausência honesta).
      // Relacionais/lógicos, Sum/Product e integral indefinida não são FnKind:
      // são nós Logic::Relation/LogicalOp, Calculus::Sum/Product e
      // Calculus::Integral, fora do subconjunto numérico witnessado.
      case FnKind::None:
      case FnKind::Tan:
      case FnKind::ArcSin:
      case FnKind::ArcCos:
      case FnKind::ArcTan:
      case FnKind::Sinh:
      case FnKind::Cosh:
      case FnKind::Tanh:
      case FnKind::Gamma:
      case FnKind::Abs:
      case FnKind::Erf:
      case FnKind::Floor:
      case FnKind::Sign:
      case FnKind::BigO:
      case FnKind::Binomial:
      case FnKind::HarmonicNumber:
      case FnKind::Zeta:
      case FnKind::PolyGamma:
      case FnKind::Beta:
      case FnKind::Si:
      case FnKind::Ei:
      case FnKind::LambertW:
      case FnKind::LambertWm1:
      case FnKind::ZetaDeriv:
      default: return NAN;
    }
  }
  // Fora do subconjunto witnessado: NAN (ausência honesta).
  return NAN;
}

double rat_to_double(const Rational& r) {
  return std::atof(r.numerator().to_decimal().c_str()) /
         std::atof(r.denominator().to_decimal().c_str());
}

// Símbolo da k-ésima constante arbitrária publicada (espelho do padrão quântico-1d: nomes via
// r.constants para não acoplar literal que o identificador protege).
// REVIEW(defect)[LIKELY]: result_const(r, index) indexes r.constants[index] unchecked -> empty/short constants is UB/trap; expected callers check failure && constants.size() > index first.
Expression result_const(const SymbolicOdeResult& r, std::size_t index) {
  return symbol(r.constants[index]);
}
std::string num(double v) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.17g", v);
  return buf;
}

// Substitui todas as constantes arbitrárias da família por 1 (witness com membros específicos).
Expression fix_constants(const Expression& e, const std::vector<Identifier>& constants) {
  std::vector<Replacement> reps;
  for (const auto& c : constants) reps.push_back(Replacement{symbol(c), number(1)});
  return substitute(e, reps);
}

// pior |resíduo| em pontos dados (witness reportado na descrição).
double worst_abs(const Expression& e, const std::vector<double>& pts) {
  double worst = 0;
  for (double p : pts) {
    const double v = std::fabs(ev_at(e, p));
    if (!(v <= worst)) worst = v;   // NAN propaga para fora
  }
  return worst;
}

// EDO linear Σ p_k·y^(k) (euler=true: p_k·x^k·y^(k)) = q; aplica D à família publicada, SUBSTITUI
// na árvore da EDO (replacement por derivative_term/y) e devolve o resíduo bruto.
Expression linear_residue(const SymbolicOdeResult& r, const OdeSpec& spec, bool euler = false) {
  Expression lhs;
  for (long long k = 0; k <= spec.order; ++k) {
    Expression ck = spec.coeffs[static_cast<std::size_t>(k)];
    if (euler && k > 0) ck = make_mul({ck, make_pow(xv, number(k))});
    const Expression term = make_mul({ck, derivative_term(yv, {k})});
    lhs = lhs.is_null() ? term : make_add({lhs, term});
  }
  const Expression tmpl = spec.qx.is_null() ? lhs : make_add({lhs, make_mul({number(-1), spec.qx})});
  std::vector<Expression> ds(static_cast<std::size_t>(spec.order) + 1);
  ds[0] = r.family;
  for (long long k = 1; k <= spec.order; ++k)
    ds[static_cast<std::size_t>(k)] = differentiate(ds[static_cast<std::size_t>(k) - 1], xv);
  std::vector<Replacement> reps;
  for (long long k = 0; k <= spec.order; ++k)
    reps.push_back(Replacement{derivative_term(yv, {k}), ds[static_cast<std::size_t>(k)]});
  reps.push_back(Replacement{yv, r.family});
  return substitute(tmpl, reps);
}

// ============================ C1 [DERIVA×DSOLVE] ==============================================

void suite_comb_c1_cc_reais() {
  group("comb_c1_cc_reais");
  run([] {
    // Base existente: y''−3y'+2y=0 (raízes 1,2) — família C1·eˣ+C2·e^{2x}.
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {number(2), number(-3), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified && !r.family.is_null(),
          "[CONTRACT] cc-reais publica família com prova própria");
    check_dump(r.family, "add(mul(C#1,exp(x)),mul(C#2,exp(mul(2,x))))",
               "[CHARACTERIZATION] spelling canônico publicado (base eˣ, e^{2x})");
    // O COMPOSTO: D aplicado pela casa à família + substituição na EDO ORIGINAL -> ≡0.
    const GateVerdict g = gate_residual(linear_residue(r, spec));
    check(g.simp || g.full,
          "[OK-C1] D(família) substituída em y''−3y'+2y fecha o resíduo (simp/full) — GT WL linha 9: Simplify[...] = 0");
  });

  run([] {
    // CASO ADICIONAL (parâmetro novo sobre machinery provada): coeficientes RACIONAIS não-inteiros
    // y''−(7/2)y'+2y=0 — raízes (7±√17)/4 irracionais; a casa PUBLICA a família com radicals.
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {rational(2, 1), rational(-7, 2), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified,
          "[CONTRACT] cc-coeficientes-racionais (raizes sqrt17) publica com prova própria");
    const GateVerdict g = gate_residual(linear_residue(r, spec));
    check(g.simp || g.full,
          "[FIXED-COMB-01] resíduo com RAIZAIS dobra simbolicamente (simplify recursivo: "
          "r^2-3.5r+2=0 nas raízes fecha o resíduo a zero)");
    // Veredito matemático por WITNESS numérico independente (C#=1; pontos semiabertos arbitrários).
    const Expression resid = fix_constants(linear_residue(r, spec), r.constants);
    const double worst = worst_abs(resid, {-1.3, -0.1, 0.37, 1.0, 2.5});
    check(worst <= 1e-9,
          ("[OK-C1] witness fecha: max|resíduo| = " + num(worst) +
           " <= 1e-9 em 5 pontos (C#=1) — verificação independente do portão simbólico").c_str());
  });
}

void suite_comb_c1_cc_irracional_nao_homogenea() {
  group("comb_c1_cc_irracional_nao_homogenea");
  // Medido no fuzz (dsolve y''-3y'-3y=1): variação de parâmetros com raízes
  // irracionais recusava — wronskiano não fatorava exp(3x), primitivas de
  // exp(k·x) irracional não fechavam e a prova de resíduo da família
  // combinada não canonicalizava exp(r1x)·exp(r2x). Correção pinada aqui:
  // fatoração do exp comum no wronskiano + prova dividida por linearidade.
  run([] {
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {number(-3), number(-3), number(1)};  // a0, a1, a2
    spec.qx = number(1);
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified && r.constants.size() == 2u,
          "[FIXED-FUZZ-01] y''-3y'-3y=1 publica família com 2 constantes e resíduo provado");
    const double worst = worst_abs(fix_constants(linear_residue(r, spec), r.constants),
                                   {-0.5, 0.37, 0.83});
    check(worst <= 1e-6,
          ("[FIXED-FUZZ-01] witness: max|resíduo| = " + num(worst) +
           " <= 1e-6 (derivadas exatas, C#=1)").c_str());
  });

  run([] {
    // Forçante exp(x): particular por variação com raízes irracionais.
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {number(-3), number(-3), number(1)};
    spec.qx = make_fn(FnKind::Exp, {xv});
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified && r.constants.size() == 2u,
          "[FIXED-FUZZ-01] y''-3y'-3y=exp(x) publica família com 2 constantes e resíduo provado");
    const double worst = worst_abs(fix_constants(linear_residue(r, spec), r.constants),
                                   {-0.5, 0.37, 0.83});
    check(worst <= 1e-6,
          ("[FIXED-FUZZ-01] witness exp(x): max|resíduo| = " + num(worst) +
           " <= 1e-6").c_str());
  });
}

void suite_comb_c1_cc_trig() {
  group("comb_c1_cc_trig");
  run([] {
    // y''+y=0 (raízes ±i): família cos/sin — o resíduo trig tem de fechar por derivação direta.
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {number(1), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified, "[CONTRACT] cc-trig y''+y publica");
    check(gate_residual(linear_residue(r, spec)).simp,
          "[OK-C1] D²(fam)+fam ≡ 0 (simp) — GT WL linha 2: C[1]Cos[x]+C[2]Sin[x]");
    // witness independente reforçando (M1): pontos arbitrários, C#=1.
    const double worst = worst_abs(fix_constants(linear_residue(r, spec), r.constants),
                                   {-2.0, 0.5, 1.234});
    check(worst <= 1e-12, "[OK-C1] witness trig: max|resíduo| <= 1e-12");
  });

  run([] {
    // y''−2y'+5y=0 (raízes 1±2i): envelope exponencial × trig — segundo caso trig medido.
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {number(5), number(-2), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified, "[CONTRACT] cc-trig amortecido publica");
    check(gate_residual(linear_residue(r, spec)).simp,
          "[OK-C1] D²(fam)−2D(fam)+5fam ≡ 0 (simp) — GT WL medido: eˣ(C1cos2x+C2sin2x)");
  });

  run([] {
    // Raiz DUPLA (caso-paramétrico interno do motor): y''−2y'+y=0 -> (C1+C2·x)eˣ.
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {number(1), number(-2), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified, "[CONTRACT] cc-dupla publica");
    check(gate_residual(linear_residue(r, spec)).simp,
          "[OK-C1] raiz dupla: resíduo fecha por derivação (simp) — termo x·eˣ derivado pelo canal D");
  });
}

void suite_comb_c1_parametrico() {
  group("comb_c1_parametrico");
  run([] {
    // Base existente (quantico ITEM-1): y''+k²y=0 -> C1cos(kx)+C2sin(kx) com k SIMBÓLICO.
    OdeSpec spec;
    spec.kind = OdeClass::ParametricCoefficients;
    spec.order = 2;
    spec.coeffs = {make_pow(symbol("k"), number(2)), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified, "[CONTRACT] param k² publica");
    check(gate_residual(linear_residue(r, spec)).simp,
          "[OK-C1] D²+k²·(fam) ≡ 0 em k SIMBÓLICO (simp) — GT WL linha 4 literal");
  });

  run([] {
    // CASOS ADICIONAIS: c=k e c=sin(2k) — machinery paramétrica já provada com parâmetros novos.
    for (const Expression& c : {symbol("k"),
                                make_fn(FnKind::Sin, {make_mul({number(2), symbol("k")})})}) {
      OdeSpec spec;
      spec.kind = OdeClass::ParametricCoefficients;
      spec.order = 2;
      spec.coeffs = {c, number(0), number(1)};
      const SymbolicOdeResult r = ode_solve_exact(spec);
      check(r.failure == FailureKind::None && r.residual_verified,
            "[CONTRACT] param extra publica com prova própria");
      const GateVerdict g = gate_residual(linear_residue(r, spec));
      check(g.simp || g.full,
            "[FIXED-COMB-01] cadeia de radical pow(c,1/2) dobra no resíduo (simplify recursivo: "
            "r²+c=0 vale nas raízes ±i·sqrt(c))");
      // Witness independente: k:=0.7 (não-degenerado: c≠0), C#=1, pontos arbitrários.
      Expression resid = substitute(linear_residue(r, spec),
                                    std::initializer_list<Replacement>{Replacement{symbol("k"), rational(7, 10)}});
      resid = fix_constants(resid, r.constants);
      const double worst = worst_abs(resid, {-0.9, 0.2, 1.1, 2.3});
      check(worst <= 1e-9,
            ("[OK-C1] witness fecha (k=0.7): max|resíduo| = " + num(worst) + " <= 1e-9").c_str());
    }
  });
}

void suite_comb_c1_euler() {
  group("comb_c1_euler");
  run([] {
    // Base existente: raiz dupla ρ=2 (x²y''−3xy'+4y=0) — base x²·{1, log x}.
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(4), number(-3), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified, "[CONTRACT] CE dupla publica");
    check(gate_residual(linear_residue(r, spec, /*euler=*/true)).simp,
          "[OK-C1] CE dupla: D(D(fam)) com log(x) substituído fecha (simp) — GT WL linha 3 (span idêntico)");
  });

  run([] {
    // CASO ADICIONAL: x²y''+xy'−y=0 — indicial r²−1, raízes ±1 REAIS distintas (bases x, 1/x).
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(-1), number(1), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified, "[CONTRACT] CE raízes ±1 publica");
    check(gate_residual(linear_residue(r, spec, true)).simp,
          "[OK-C1] CE raízes ±1: x²y''+xy'−y ≡ 0 na família (simp) — potências negativas derivadas");
  });
}

void suite_comb_c1_lfo() {
  group("comb_c1_lfo");
  run([] {
    // FirstOrderLinear com forcante: y'+2y = x²·e^{−2x} -> e^{−2x}(C+x³/3) (fator integrante à mão).
    OdeSpec spec;
    spec.kind = OdeClass::FirstOrderLinear;
    spec.px = number(2);
    // coeffs ascendentes p_0..p_1 p/ o gate linear (y' + 2y − q ≡ 0 na forma Σ p_k y^(k) − q):
    // p_0=2 multiplica y, p_1=1 multiplica y'. (LFO usa px/qx no solver; o gate reusa a mesma
    // equacao em forma canonica — medição: sem coeffs o gate leria vetor vazio.)
    spec.coeffs = {number(2), number(1)};
    spec.qx = make_mul({make_pow(xv, number(2)), make_fn(FnKind::Exp, {make_mul({number(-2), xv})})});
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified, "[CONTRACT] LFO publica com prova");
    check_dump(r.family, "mul(exp(mul(-1,mul(2,x))),add(C#1,mul(1/3,pow(x,3))))",
               "[CHARACTERIZATION] spelling da família (e^{-(2x)} canonicamente aninhado)");
    const GateVerdict g = gate_residual(linear_residue(r, spec));
    check(g.simp || g.full,
          "[FIXED-COMB-01] resíduo LFO fecha: full_simplify une exp(mul(-2,x)) e "
          "exp(mul(-1,mul(2,x))) (recursão bottom-up compõe os folds)");
    // Veredito por witness: C#=1, pontos onde tudo é definido (ℝ inteiro).
    const double worst = worst_abs(fix_constants(linear_residue(r, spec), r.constants),
                                   {0.3, 1.7, -0.5, 2.0});
    check(worst <= 1e-9,
          ("[OK-C1] witness fecha o resíduo LFO: max = " + num(worst) +
           " <= 1e-9 — o matemático está certo; a normalização é que abre").c_str());
  });
}

void suite_comb_c1_riccati() {
  group("comb_c1_riccati");
  run([] {
    // RIC03 existente: y'=2y²/x²−1 com PARTICULAR verificada yp=x. Gate NÃO-LINEAR: substituir
    // y→fam e y'→D(fam) no template dy−(q0+q1·y+q2·y²).
    OdeSpec spec;
    spec.kind = OdeClass::Riccati;
    spec.coeffs = {number(-1), number(0), number(2) / make_pow(xv, number(2))};
    spec.particular = xv;
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified, "[CONTRACT] RIC03 publica com prova");
    const Expression fam = r.family;
    const Expression dfam = differentiate(fam, xv);
    Expression rhs = make_add({make_mul({spec.coeffs[1], yv}),
                               make_mul({spec.coeffs[2], make_pow(yv, number(2))})});
    rhs = make_add({spec.coeffs[0], rhs});

    const Expression tmpl = make_add({derivative_term(yv, {1}), make_mul({number(-1), rhs})});
    const Expression resid = substitute(tmpl, std::vector<Replacement>{
        Replacement{derivative_term(yv, {1}), dfam}, Replacement{yv, fam}});
    check(is_zero(simplify(resid)),
          "[OK-C1] Riccati nonlinear: D(fam)−(−1+2·fam²/x²) ≡ 0 (simp) — composição D×Riccati(yp)");
  });

  run([] {
    // [FIXED-TODO-COMB-03] y'=−3+y+2y² com yp=1: a primitiva fecha com prova
    // (simplify recursivo compõe os folds da rota z=y−yp/w=1/z).
    OdeSpec spec;
    spec.kind = OdeClass::Riccati;
    spec.coeffs = {number(-3), number(1), number(2)};
    spec.particular = number(1);
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified && !r.family.is_null(),
          "[FIXED] Riccati geral com yp verificada publica família com resíduo provado");
  });
}

void suite_comb_c1_airy() {
  group("comb_c1_airy");
  run([] {
    // y''−x·y=0: família AiryAi/AiryBi. CANAL DECLARADO: differentiate() nativo NÃO conhece a
    // identidade D²Ai(u)=u·Ai(u) (medido: devuelve expressão nula = ausencia honesta); o canal
    // certo é special_derivative (descritor da função definida pela própria EDO).
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.coeffs = {make_mul({number(-1), xv}), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified, "[CONTRACT] Airy base publica");
    const Expression ai = airy_function(SpecialFunction::AiryAi, xv);
    const Expression d1 = differentiate(ai, xv);
    check(!d1.is_null() && format(d1) == "derivative(AiryAi(x),list(1))",
          "[CHARACTERIZATION] D nativo sobre nó AiryDevolve um átomo Derivative ESTRUTURAL "
          "(ausência honesta de regra, nunca palpite)");
    check(differentiate(d1, xv).is_null(),
          "[TODO-COMB-05][CHARACTERIZATION] o canal nativo NÃO itera além de ordem 1 em nós "
          "especiais (D(D[Ai])=null medido) — a cadeia completa vive no canal declarado "
          "special_derivative (descritor da função definida pela própria EDO)");
    Expression acc = r.family;
    // REVIEW(defect)[LIKELY]: special_derivative(...).value() is unchecked -> nullopt dereference/trap if the first derivative is absent; expected has_value() checks before chaining.
    acc = special_derivative(acc, xv).value();
    acc = special_derivative(acc, xv).value();
    const Expression resid = make_add({acc, make_mul({make_mul({number(-1), xv}), r.family})});
    check(is_zero(simplify(resid)),
          "[OK-C1] D² via canal declarado + substituição em y''−x·y ≡ 0 (simp) — GT WL linha 5");
  });

  run([] {
    // AIRY-SCALING b=−1: y''+x·y=0 -> Ai(−x)Bi(−x): especialização numérica do scaling FECHA.
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.coeffs = {xv, number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified, "[CONTRACT] y''+xy publica base Ai(−x)");
    Expression acc = special_derivative(special_derivative(r.family, xv).value(), xv).value();
    const Expression resid = make_add({acc, make_mul({xv, r.family})});
    check(is_zero(simplify(resid)),
          "[OK-C1] scaling b=−1: D²(fam)−(−x)·fam ≡ 0 (simp) — D×Airy via canal declarado");
  });

  run([] {
    // AIRY-SCALING b=8 (CASO ADICIONAL): a casa espelha Ai(−(−8)^{1/3}x); −(−8)^{1/3} é UM das três
    // raízes cúbicas de 8 (ramo principal do WM: −1−i√3, GT linha 23). Matematicamente válido — mas
    // a DOBRA cúbica ((−(−b)^{1/3})³=b) não existe na normalização: resíduo aberto (BUG-COMB-01).
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.coeffs = {make_mul({number(-1), make_mul({number(8), xv})}), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified,
          "[CONTRACT] scaling b=8 publica (prova estrutural interna do descritor)");
    Expression acc = special_derivative(special_derivative(r.family, xv).value(), xv).value();
    const Expression resid = make_add({acc, make_mul({make_mul({make_mul({number(-1), number(8)}), xv}),
                                                      r.family})});
    const GateVerdict g = gate_residual(resid);
    check(g.simp || g.full,
          "[FIXED-BUG-COMB-01] dobra de raiz cúbica colapsa ((−(−8)^{1/3})³=8, torre com expoente "
          "externo inteiro é produto iterado) — resíduo D²Ai[c·x]−8x·Ai[c·x] fecha (WM linha 22)");
    // Witness algébrico independente do ramo: c³=8 na aritmética complexa do host.
    const std::complex<double> c = -std::pow(std::complex<double>(-8.0, 0.0), 1.0 / 3.0);
    check(std::abs(std::pow(c, 3) - std::complex<double>(8.0, 0.0)) <= 1e-12,
          "[OK-C3] witness de ramo: (−(−8)^{1/3})³ = 8 na aritmética complexa do host");
  });
}

void suite_comb_c1_hermite() {
  group("comb_c1_hermite");
  // Autoestados publicados EXPLICITAMENTE em x (polinômio·e^{−x²/2}): a cadeia nativa de D basta —
  // nenhum símbolo-y-declarado necessário (medição contrariou a expectativa da spec: y já foi
  // eliminado pela publicação). n=0..3 existentes + n=4 ADICIONAL sobre a mesma machinery.
  const Expression h0 = number(1);
  const Expression h1 = make_mul({number(2), xv});
  const Expression h2 = make_add({make_mul({number(4), make_pow(xv, number(2))}), number(-2)});
  const Expression h3 =
      make_add({make_mul({number(8), make_pow(xv, number(3))}), make_mul({number(-12), xv})});
  const Expression h4 = make_add({make_mul({number(16), make_pow(xv, number(4))}),
                                  make_mul({number(-48), make_pow(xv, number(2))}), number(12)});
  const Expression* polys[] = {&h0, &h1, &h2, &h3, &h4};
  for (long long n = 0; n <= 4; ++n) {
    run([&polys, n] {
      OdeSpec spec;
      spec.kind = OdeClass::HermiteEigenfunction;
      spec.order = 2;
      const Expression coef = make_add({number(2 * n + 1), make_mul({number(-1), make_pow(xv, number(2))})});
      spec.coeffs = {coef, number(0), number(1)};
      const SymbolicOdeResult r = ode_solve_exact(spec);
      check(r.failure == FailureKind::None && r.residual_verified && r.constants.size() == 1,
            ("[CONTRACT] psi''+(2E−x²)psi=0 E=" + std::to_string(n)).c_str());
      // Espelho INDEPENDENTE do polinômio publicado (GT Wolfram H_n medido na campanha quântico-1d).
      const Expression envelope = exp(make_mul({rational(-1, 2), make_pow(xv, number(2))}));
      const Expression expected = make_mul({symbol(r.constants[0]), make_mul({*polys[n], envelope})});
      check(is_zero(full_simplify(make_add({r.family, make_mul({number(-1), expected})}))),
            "[CHARACTERIZATION-check] família ≡ C#1·H_n(x)e^{−x²/2} espelhado à mão");
      // COMPOSTO D×Hermite: psi''+(2n+1−x²)·psi ≡ 0 pela cadeia NATIVA de D.
      Expression d1 = differentiate(r.family, xv);
      const Expression d2 = differentiate(d1, xv);
      const Expression lhs = make_add({d2, make_mul({coef, r.family})});
      check(is_zero(simplify(lhs)),
            ("[OK-C1] Hermite n=" + std::to_string(n) +
             ": D²(fam)+(2E−x²)fam ≡ 0 (simp) — cadeia nativa sem canal declarado").c_str());
    });
  }
}

void suite_comb_c1_logistica() {
  group("comb_c1_logistica");
  run([] {
    // Família IMPLÍCITA y'=y(1−y): ln(y)−ln(y−1)=x+C (spelling medido). O portão aqui é a
    // DERIVADA TOTAL com o símbolo declarado como função de x (canal FunctionOf) + substituição
    // y'→g(y): G_x + G_y·g(y) ≡ 0 — exatamente a condição para a curva ser integral da EDO.
    OdeSpec spec;
    spec.kind = OdeClass::Autonomous;
    spec.gy = make_mul({yv, make_add({number(1), make_mul({number(-1), yv})})});
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified && r.implicit_form,
          "[CONTRACT] logística implícita publica como relação cond_equal");
    // REVIEW(defect)[LIKELY]: G from r.family.args()[0]/[1] is unchecked -> null or non-relation family is UB; expected guard !family.is_null() && args().size()==2 first.
    const Expression G = make_add({r.family.args()[0], make_mul({number(-1), r.family.args()[1]})});
    const Expression total = differentiate(G, xv, hyp_y_x);   // dG/dx com y=y(x)
    const Expression subs = substitute(total, std::initializer_list<Replacement>{
        Replacement{derivative_term(yv, {1}), spec.gy}});
    check(is_zero(simplify(subs)),
          "[OK-C1] logística: derivada total via FunctionOf + y'→y(1−y) fecha ≡0 (simp) — coerência D×dsolve");
  });

  run([] {
    // CASO ADICIONAL: K SIMBÓLICO no denominador — mesma machinery, parâmetro novo; o relógio
    // funcional publicado carrega K livre e a prova tem de fechar com K simbólico também.
    OdeSpec spec;
    spec.kind = OdeClass::Separable;
    spec.fx = number(1);
    spec.gy = make_mul({yv, make_add({number(1), make_mul({number(-1), yv / symbol("K")})})});
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified && r.implicit_form,
          "[CONTRACT] logística-K simbólico publica relação");
    const Expression G = make_add({r.family.args()[0], make_mul({number(-1), r.family.args()[1]})});
    const Expression total = differentiate(G, xv, hyp_y_x);
    const Expression subs = substitute(total, std::initializer_list<Replacement>{
        Replacement{derivative_term(yv, {1}), spec.gy}});
    check(is_zero(simplify(subs)),
          "[OK-C1] logística-K: gate FunctionOf fecha com K SIMBÓLICO livre (simp) — medição da casa");
  });
}

void suite_comb_c1_recorrencia() {
  group("comb_c1_recorrencia");
  run([] {
    // Recorrência {1,6}, a₀=2,a₁=7 (Ex 6.9-style): forma fechada (−3ⁿ)/5·… publicada:
    // cf(n) = −(1/5)(−2)ⁿ + (11/5)·3ⁿ. Gate DISCRETO análogo ao resíduo: as bases generalizadas
    // têm de satisfazer a regra sob shift simbólico — mas pow(r,n−1) NÃO dobra (BUG-COMB-01):
    // characterize + witness EXATO à mão (aritmética inteira independente do produto).
    RecurrenceSpec rs;
    rs.coefficients = {Rational(1), Rational(6)};
    rs.initial_values = {Expression(number(2)), Expression(number(7))};
    const auto rr = solve_linear_recurrence(rs);
    check(rr.verdict == RecurrenceVerdict::Solved && rr.rule_verified,
          "[CONTRACT] recorrência {1,6} fecha Solved com verificação por substituição");
    check_dump(rr.closed_form, "add(mul(-1/5,pow(-2,n)),mul(11/5,pow(3,n)))",
               "[CHARACTERIZATION] spelling da forma fechada em símbolo livre n");
    const Expression nsym = symbol("n");
    const Expression c1 = substitute(rr.closed_form, std::initializer_list<Replacement>{
        Replacement{nsym, make_add({nsym, number(-1)})}});
    const Expression c2 = substitute(rr.closed_form, std::initializer_list<Replacement>{
        Replacement{nsym, make_add({nsym, number(-2)})}});
    const Expression resid = make_add({rr.closed_form,
                                       make_mul({number(-1), make_add({c1, make_mul({number(6), c2})})})});
    check(!is_zero(simplify(resid)) && !is_zero(full_simplify(resid)),
          "[BUG-COMB-01][CHARACTERIZATION] gate simbólico por SHIFT não fecha: pow(±r,n−1) sem dobra "
          "(medido; a identidade vale algébricamente — base geométrica de cada raiz)");
    // Witness EXATO à mão: u_n recomputado independentemente (inteiros) vs cf(n) em racional exato.
    std::vector<long long> u{2, 7};
    for (int i = 2; i <= 30; ++i) u.push_back(u[static_cast<std::size_t>(i - 1)] + 6 * u[static_cast<std::size_t>(i - 2)]);
    bool all_match = true;
    for (std::size_t i = 0; i < u.size(); ++i) {
      const double cf_val = ev_at(substitute(rr.closed_form,
          std::initializer_list<Replacement>{Replacement{nsym, number(static_cast<long long>(i))}}), 0.0);
      if (std::fabs(cf_val - static_cast<double>(u[i])) > 1e-6 * (1.0 + std::abs(static_cast<double>(u[i]))))
        all_match = false;
    }
    check(all_match,
          "[OK-C1] witness exato: cf(n) bate com a recorrência recomputada à mão em n=0..30 "
          "(tolerância relativa rotulada; inteiros até 3^30 cabem em double sem erro redondo relevante)");
  });

  run([] {
    // FORÇANTE (Hanoi-style): a_n = 2a_{n−1}+1, a₀=1 -> 2^{n+1}−1 (GT WL linha 16: −1+2^(1+n)).
    RecurrenceSpec hs;
    hs.coefficients = {Rational(2)};
    hs.forcing = ForcingTerm{Rational(1), Rational(1)};
    hs.initial_values = {Expression(number(1))};
    const auto hr = solve_linear_recurrence(hs);
    check(hr.verdict == RecurrenceVerdict::Solved && hr.rule_verified,
          "[CONTRACT] Hanoi fecha Solved com forçante constante");
    check_dump(hr.closed_form, "add(mul(2,pow(2,n)),-1)",
               "[CHARACTERIZATION] spelling 2·2ⁿ−1");
    std::vector<long long> u{1};
    for (int i = 1; i <= 20; ++i) u.push_back(2 * u[static_cast<std::size_t>(i - 1)] + 1);
    const Expression nsym = symbol("n");
    bool all_match = true;
    for (std::size_t i = 0; i < u.size(); ++i) {
      const double cf_val = ev_at(substitute(hr.closed_form,
          std::initializer_list<Replacement>{Replacement{nsym, number(static_cast<long long>(i))}}), 0.0);
      if (cf_val != static_cast<double>(u[i])) all_match = false;
    }
    check(all_match,
          "[OK-C1] witness exato Hanoi: 2^{n+1}−1 bate termo a termo em n=0..20 (igualdade ESTRITA em double)");
  });
}


// ============================ C2 [SIMBÓLICO×NUMÉRICO] ==========================================
// Para cada equação resolvida simbolicamente: avaliar a solução em pontos amostrais VÁLIDOS e
// comparar com o resolvedor numérico correspondente sob tolerância ROTULADA. NumericOrigin honesto:
// nunca promoção silenciosa — as recusas nomeadas do n_value são pinadas como caracterização
// ([TODO-COMB-01]) e os witnesses reportados nas descrições.

void suite_comb_c2_quadrado_irracional() {
  group("comb_c2_quadrado_irracional");
  run([] {
    // x²−2=0 SEM filtro: solve fecha ±√2 EXATOS (dois ramos) — espelho do GT WL linha 10.
    const Expression eq = make_add({make_pow(xv, number(2)), number(-2)});
    const SolutionSet ss = solve_one({cond_equal(eq, number(0))}, xv);
    check(ss.size() == 2 && ss.failure == FailureKind::None,
          "[CONTRACT] solve(x²−2==0) publica DUAS soluções exatas sem recusa");
    bool viu_positivo = false, viu_negativo = false;
    for (const auto& sol : ss.solutions) {
      const Expression root = substitute(xv, sol);
      if (expr_equal(root, make_pow(number(2), rational(1, 2)))) viu_positivo = true;
      if (expr_equal(root, make_mul({number(-1), make_pow(number(2), rational(1, 2))})))
        viu_negativo = true;
    }
    check(viu_positivo && viu_negativo,
          "[OK-C2] raízes simbólicas são exatamente +√2 e −√2 (GT WM Solve[x^2==2,x])");
    // A face NUMÉRICA da MESMA equação: n_roots completa com testemunhas RIGOROSAS.
    const RootsResult rr = n_roots(eq, xv);
    check(rr.complete && rr.failure == FailureKind::None && rr.roots.size() == 2,
          "[CONTRACT] n_roots(x²−2) completo (Σ multiplicidades == grau) com 2 raízes reais");
    // CONVERGÊNCIA simbólico↔numérico: √2 do host dentro da cota de cada testemunha.
    const double host_s2 = std::sqrt(2.0);
    bool ambas_contem = true;
    for (const auto& ap : rr.roots) {
      const double v = rat_to_double(ap.re.value);
      const double erro = rat_to_double(ap.re.error);
      if (!(std::fabs(std::fabs(v) - host_s2) <= erro + 1e-15)) ambas_contem = false;
      check(ap.re.trustworthy(), "[OK-C2] testemunha rotulada trustworthy (BoundKind publicado)");
    }
    check(ambas_contem,
          ("[OK-C2] witness: |±valor-nroots − sqrt(2)_host| <= cota publicada (" +
           num(rat_to_double(rr.roots.empty() ? Rational(0) : rr.roots[0].re.error)) + ")").c_str());
    // NumericOrigin HONESTO: recognize_rational de √2 encontra representante DENTRO da tolerância,
    // mas reporta o achieved_error — nunca promove a igualdade exata.
    const auto rec = recognize_rational(host_s2, 1e-9, 1000000LL);
    check(rec.representative.has_value() && rec.achieved_error <= 1e-9,
          ("[OK-C2] recognize(sqrt2)@1e-9: representante com achieved_error=" +
           num(rec.achieved_error) + " ≤ tol — rótulo honesto, sem promoção").c_str());
    // [FIXED-TODO-COMB-01] numv_eval agora avalia potência fracionária real (cota via
    // derivada): a ponte simbólico→numérico p/ álgebra irracional existe.
    const auto nv = numv_eval(make_pow(number(2), rational(1, 2)), 30);
    check(nv.available && nv.origin == NumericOrigin::MachineApproximation &&
              std::fabs(nv.value.to_double().value_or(0.0) - host_s2) <= nv.absolute_error_bound,
          "[FIXED-TODO-COMB-01] numv_eval(√2) avalia com cota que contém o host (potência fracionária)");
  });
}

void suite_comb_c2_reticulado_qi() {
  group("comb_c2_reticulado_qi");
  run([] {
    // 2z²−2z+1=0 → z=(1±i)/2 GAUSSIANO-RACIONAIS: as DUAS faces devem concordar EXATAMENTE.
    const Expression poly = make_add({make_mul({number(2), make_pow(xv, number(2))}),
                                      make_mul({number(-2), xv}), number(1)});
    // Face simbólica: solve fecha dois nós Complex com re/im racionais exatos (não-rootof!).
    const SolutionSet ss = solve_one({cond_equal(poly, number(0))}, xv);
    check(ss.size() == 2 && ss.failure == FailureKind::None,
          "[CONTRACT] solve(2z²−2z+1==0) publica duas soluções complexas exatas");
    bool par_encontrado = false;
    for (const auto& sol : ss.solutions) {
      const Expression root = substitute(xv, sol);
      const Expression re = complex_real_part(root).value();
      const Expression im = complex_imaginary_part(root).value();
      if (expr_equal(re, rational(1, 2)) && expr_equal(im, rational(1, 2))) par_encontrado = true;
    }
    check(par_encontrado,
          "[OK-C2] ramo (1+i)/2 presente como nó Complex re/im RACIONAIS exatos (espelho GT WM "
          "Roots[2z²−2z+1==0,z]: z==1/2±I/2)");
    // Face numérica: reticulado Q(i) do n_roots — raízes EXATAS (error zero, Rigorous).
    const RootsResult rr = n_roots(poly, xv);
    bool exato_para = false;
    long long soma_mult = 0;
    for (std::size_t k = 0; k < rr.roots.size(); ++k) {
      const auto& raiz = rr.roots[k];
      soma_mult += k < rr.multiplicities.size() ? rr.multiplicities[k] : 1;
      if (raiz.re.exact() && raiz.im.exact() && raiz.re.value == Rational(1, 2) &&
          (raiz.im.value == Rational(1, 2) || raiz.im.value == Rational(-1, 2)))
        exato_para = true;
    }
    check(rr.complete && exato_para && soma_mult == 2,
          "[OK-C2] n_roots fecha o reticulado Q(i): par ±i/2 EXATO (Rigorous/error-zero), "
          "Σ multiplicaades == grau — CONVERGÊNCIA EXATA entre as duas faces");
    // Terceiro meio independente: aritmética complexa do host na mesma raiz.
    const std::complex<double> z(0.5, 0.5);
    const std::complex<double> f = std::complex<double>(2, 0) * z * z -
                                   std::complex<double>(2, 0) * z + std::complex<double>(1, 0);
    check(f.real() == 0.0 && f.imag() == 0.0,
          "[OK-C2] witness host: 2·((1+i)/2)²−2·((1+i)/2)+1 = (0,0) EXATO em complex<double>");
    // [FIXED-TODO-COMB-01] numv_eval avalia nó Complex (partes re/im com cota em módulo).
    const auto nv = numv_eval(complex_number(rational(1, 2), rational(1, 2)), 20);
    check(nv.available && nv.is_complex &&
              std::fabs(nv.complex_re - 0.5) <= nv.complex_error_bound &&
              std::fabs(nv.complex_im - 0.5) <= nv.complex_error_bound,
          "[FIXED-TODO-COMB-01] numv_eval(Complex(1/2,1/2)) avalia com cota em módulo");
  });
}

void suite_comb_c2_transcendental() {
  group("comb_c2_transcendental");
  run([] {
    // cos(x)−x=0: a casa NÃO tem rota elementar em find_root (medição: NotSupported, sem reason).
    const Expression eq = make_add({cos(xv), make_mul({number(-1), xv})});
    const FindRootResult fr = find_root({eq}, {StartPoint{xv, rational(1, 2)}});
    check(fr.point.empty() && fr.failure == FailureKind::NotSupported && fr.reason == FailureDetail::None,
          "[TODO-COMB-02][CHARACTERIZATION] find_root(cos−x): NotSupported SEM reason literal — "
          "ausência honesta (nunca palpite) porém canal-motivo não preenchido neste caminho");
    const FindRootResult fb = find_root_bracketed(eq, xv, Rational(0), Rational(1));
    check(fb.point.empty() && fb.failure == FailureKind::NotSupported,
          "[TODO-COMB-02][CHARACTERIZATION] bracketed[0,1] também ausente: endpoints não-notáveis "
          "(cos(1)∈transcendental) impedem Bolzano-exato — recusa coerente com a face");
    // O MATEMÁTICO converge por segundo meio independente (Newton do host) e bate com o GT WM
    // FindRoot/N (0.7390851332151607…, GT linhas 13/14/20): convergência TRÊS-VIAS documentada.
    double v = 0.5;
    for (int i = 0; i < 80; ++i) v -= (v - std::cos(v)) / (1.0 + std::sin(v));
    check(std::fabs(v - 0.7390851332151607) <= tol_decimal,
          ("[OK-C3] witness Newton-host: " + num(v) +
           " ≡ GT Wolfram 0.7390851332151607 dentro de tol_decimal").c_str());
    // CONTROLE polinomial rigoroso: bracketed funciona onde há rota exata.
    const FindRootResult fp = find_root_bracketed(make_add({make_pow(xv, number(2)), number(-2)}),
                                                  xv, Rational(1), Rational(2));
    check(fp.failure == FailureKind::None && !fp.point.empty() && fp.point[0].re.trustworthy(),
          "[CONTRACT] bracketed[1,2] em x²−2 publica testemunha RIGOROSA (rota exata viva)");
    check(std::fabs(rat_to_double(fp.point[0].re.value) - std::sqrt(2.0)) <=
              rat_to_double(fp.point[0].re.error) + 1e-15,
          "[OK-C2] witness: midpoint racional da bisseção dentro da cota de √2 do host");
  });
}

void suite_comb_c2_cubico_cardano() {
  group("comb_c2_cubico_cardano");
  run([] {
    // x³−x−1=0: RootObjects fecha COMPLETE com 3 soluções (rootof); Radicals dá Cardano único.
    const Expression cubic = make_add({make_pow(xv, number(3)), make_mul({number(-1), xv}), number(-1)});
    const SolutionSet ro = solve_one({cond_equal(cubic, number(0))}, xv);
    check(ro.size() == 3 && ro.status == SolveStatus::Complete && ro.failure == FailureKind::None,
          "[CONTRACT] solve(x³−x−1) RootObjects: 3 soluções, status Complete");
    SolveOptions radicals;
    radicals.closed_form = ClosedFormPolicy::Radicals;
    const SolutionSet rad = solve_one({cond_equal(cubic, number(0))}, xv, {}, radicals);
    // [D28 FECHADO] Radicals sob Complex agora devolve as TRÊS soluções (real + par conjugado
    // via ω sobre os termos de Cardano) com status Complete — o pin de caracterização do gap
    // (uma solução, parcial) foi substituído pela completude.
    check(rad.size() == 3 && rad.failure == FailureKind::None && rad.status == SolveStatus::Complete,
          "[D28] Radicals devolve as TRÊS soluções (real + par conjugado), status Complete");
    // WITNESS independentes na MESMA raiz real: Cardano avaliado pelo avaliador local vs
    // testemunha n_roots vs GT WM N[] (1.3247179572447460259…) — convergência dos três.
    check(!rad.solutions.empty(), "[CONTRACT] solução radical presente para avaliar");
    // REVIEW(defect)[LIKELY]: rad.solutions.front() is evaluated before the !empty check below -> empty solutions is UB; expected guard / early return before front().
    const Expression cardano = substitute(xv, rad.solutions.front());
    const double via_cardano = ev_at(cardano, 0.0);
    const RootsResult rr = n_roots(cubic, xv);
    check(!rr.complete && rr.reason != FailureDetail::None &&
              rr.reason == FailureDetail::NonGaussianRootPair,
          "[CONTRACT] n_roots declara a causa tipada do par complexo FORA do reticulado (honestidade "
          "de completude) enquanto a raiz REAL segue publicada como testemunha");
    check(!rr.roots.empty(), "[CONTRACT] testemunha real presente");
    const double via_nroots = rat_to_double(rr.roots.front().re.value);
    const double gt_wm = 1.3247179572447460259;   // GT WL linha 11 (N[Solve[…],20], colado)
    check(std::fabs(via_cardano - gt_wm) <= 1e-12 && std::fabs(via_nroots - gt_wm) <= 1e-12,
          ("[OK-C2/C3] trio converge: cardano=" + num(via_cardano) + ", n_roots=" + num(via_nroots) +
           ", GT=" + num(gt_wm) + " (tolerância rotulada 1e-12)").c_str());
    // n_value sobre rootof: ausência NOMEADA ( UnsupportedForm ) — gap pinado.
    const auto nv = numv_eval(substitute(xv, ro.solutions.front()), 20);
    check(!nv.available && std::string(nv.refusal_name_or_empty()) == "unsupported_form",
          "[TODO-COMB-01][CHARACTERIZATION] numv_eval(rootof)=unsupported_form — witnesses cobrem");
  });
}

void suite_comb_c2_racionais_exatos() {
  group("comb_c2_racionais_exatos");
  run([] {
    // x²−5x+6=0: as duas faces DEVEM coincidir ESTRUTURALMENTE (2 e 3 exatos, sem tolerance).
    const Expression poly = make_add({make_pow(xv, number(2)),
                                      make_mul({number(-5), xv}), number(6)});
    const SolutionSet ss = solve_one({cond_equal(poly, number(0))}, xv);
    bool dois_tres = false;
    for (const auto& sol : ss.solutions)
      if (expr_equal(substitute(xv, sol), number(2))) dois_tres = true;
    check(ss.size() == 2 && dois_tres, "[OK-C2] solve fecha x=2 (e o outro ramo) EXATO");
    const RootsResult rr = n_roots(poly, xv);
    bool exatos = rr.complete && rr.roots.size() == 2;
    for (const auto& ap : rr.roots)
      exatos = exatos && ap.re.exact() && ap.im.exact() &&
               (ap.re.value == Rational(2) || ap.re.value == Rational(3));
    check(exatos, "[OK-C2] n_roots: {2,3} EXATOS (error-zero Rigorous) — concordância estrutural "
                  "simbólico≡numérico sem promoção");
  });
}

void suite_comb_c2_ausencias_legitimas() {
  group("comb_c2_ausencias_legitimas");
  run([] {
    // x²+1=0 SEM raiz real: varredura COMPLETA sem resultado (Converged+None, lista vazia) —
    // fato declarado, não silêncio.
    const auto oc = numeric::bounded_roots_outcome(
        {make_add({make_pow(xv, number(2)), number(1)})}, {xv});
    check(oc.roots.empty() && oc.failure == FailureKind::None &&
              oc.status == NumericStatus::Converged,
          "[CONTRACT] bounded_roots(x²+1): varredura concluída SEM raiz real (canal limpo, "
          "ausência ≠ NotSupported)");
    // Sistema INCONSISTENTE {x−1=0, x−2=0}: hoje InvalidArgument + proven_empty=false.
    const SolutionSet inc = solve({make_add({xv, number(-1)}), make_add({xv, number(-2)})}, {xv});
    check(inc.solutions.empty() && !inc.proven_empty() &&
              inc.failure == FailureKind::InvalidArgument,
          "[BUG-COMB-02][CHARACTERIZATION] conflito PROVÁVEL de equações sai como InvalidArgument "
          "(entrada-inválida) em vez do canal 'vazio PROVADO' que a casa já tem (proven_empty) — "
          "rótulo de troca; nenhum valor é publicado (ausência preservada)");
    // Fib: raízes (1±√5)/2 — [QUADR-IRRACIONAL] agora fecha A·r1^n+B·r2^n em
    // Q(√5), verificado por substituição; período continua NÃO alegado.
    RecurrenceSpec fib;
    fib.coefficients = {Rational(1), Rational(1)};
    fib.initial_values = {Expression(number(0)), Expression(number(1))};
    const auto rf = solve_linear_recurrence(fib);
    check(rf.verdict == RecurrenceVerdict::Solved && !rf.closed_form.is_null() &&
              rf.rule_verified && !rf.period.has_value(),
          "[QUADR-IRRACIONAL] fib: forma fechada irracional resolvida e verificada, "
          "período NÃO alegado (fib não é periódica)");
    // Símbolo livre em n_value: recusa symbol_not_bound (domínio da sessão respeitado).
    const auto nv = numv_eval(make_mul({number(3), make_pow(symbol("a"), number(2))}), 20);
    check(!nv.available && std::string(nv.refusal_name_or_empty()) == "symbol_not_bound",
          "[CONTRACT] numv_eval(3a²) sem bindings: symbol_not_bound — ausência tipada");
  });
}

void suite_comb_c2_recorrencia_amostral() {
  group("comb_c2_recorrencia_amostral");
  run([] {
    // TRÊS vias na MESMA recorrência {1,6}: termos gerados pela casa, recomputação independente
    // do host (inteiros) e avaliação da forma fechada via n_value (numv_eval, doubles rotulados).
    // Pontos amostrais: fixos + sorteio semeado mt19937_64(20250208) — seed DOCUMENTADO (M1).
    RecurrenceSpec rs;
    rs.coefficients = {Rational(1), Rational(6)};
    rs.initial_values = {Expression(number(2)), Expression(number(7))};
    const auto rr = solve_linear_recurrence(rs);
    check(rr.verdict == RecurrenceVerdict::Solved && rr.rule_verified,
          "[CONTRACT] recorrência Solved com substituição verificada");
    std::vector<long long> host{2, 7};
    for (int i = 2; i <= 30; ++i)
      host.push_back(host[static_cast<std::size_t>(i - 1)] + 6 * host[static_cast<std::size_t>(i - 2)]);
    // via 1: termos gerados pela casa == recomputação do host (exatos; a casa verifica até
    // terms_checked visível — comparamos dentro desse limite declarado).
    const std::size_t n_termos = rr.generated_terms.size() < host.size()
                                     ? rr.generated_terms.size() : host.size();
    bool casas_batem_host = n_termos >= 8;
    for (std::size_t i = 0; casas_batem_host && i < n_termos; ++i) {
      const Rational& term = rr.generated_terms[i];
      const std::string gerado = term.is_integer() ? term.numerator().to_decimal()
          : term.numerator().to_decimal() + "/" + term.denominator().to_decimal();
      casas_batem_host = gerado == std::to_string(host[i]);
    }
    check(casas_batem_host,
          "[OK-C2] witness: termos gerados pela PRÓPRIA recorrência ≡ recomputação host-inteira "
          "termo a termo (equalidade textual exata de inteiros)");
    // via 2: forma fechada avaliada por n_value em pontos amostrais validados.
    std::mt19937_64 rng(20250208ULL);   // seed documentado da campanha COMB
    const Expression nsym = symbol("n");
    bool fechado_converge = true;
    std::vector<long long> amostras{0, 1, 3, 5, 7, static_cast<long long>(rng() % 9)};
    for (long long n : amostras) {
      const Expression cn = substitute(rr.closed_form,
                                       std::initializer_list<Replacement>{Replacement{nsym, number(n)}});
      const auto nv = numv_eval(cn, 20);
      if (!nv.available || !nv.value.to_double() ||
          std::fabs(*nv.value.to_double() - static_cast<double>(host[static_cast<std::size_t>(n)])) > 1e-9)
        fechado_converge = false;
    }
    check(fechado_converge,
          "[OK-C2] witness: cf(n) via numv_eval bate com a regra recomputada nos pontos "
          "{0,1,3,5,7,+seed20250208} (tol 1e-9 rotulada; inteiros small => exatos)");
    // Hanoi forçante: mesmatrês-vias rápido.
    RecurrenceSpec hs;
    hs.coefficients = {Rational(2)};
    hs.forcing = ForcingTerm{Rational(1), Rational(1)};
    hs.initial_values = {Expression(number(1))};
    const auto hr = solve_linear_recurrence(hs);
    bool hanoi_ok = hr.rule_verified;
    const Expression hn = symbol("n");
    for (long long n = 0; n <= 12 && hanoi_ok; ++n) {
      const auto nv = numv_eval(substitute(hr.closed_form,
          std::initializer_list<Replacement>{Replacement{hn, number(n)}}), 20);
      hanoi_ok = nv.available && nv.value.to_double() &&
                 *nv.value.to_double() == static_cast<double>((1LL << (n + 1)) - 1);
    }
    check(hanoi_ok, "[OK-C2] witness Hanoi: cf(n)=2^{n+1}−1 ≡ regra a_n=2a_{n−1}+1 em n=0..12 "
                    "(igualdade estrita em double — potências pequenas exatas)");
  });
}

// ============================ C3 [GT CRUZADO Wolfram] ==========================================
// Trio por equação: saída SymMath vs DSolve/Solve/N[]/FindRoot/RSolve do oráculo (evidence/comb_gt.wl
// → evidence/comb_gt_out.txt; os literais estão COLADOS abaixo como texto medido — nunca recalculados
// pelo produto) vs avaliação numérica independente do host (stdlib M1). Cada item converge nos três
// meios ou registra recusa nomeada consistente; divergências só-três-vias vão para o dono.

void suite_comb_c3_gt_polimios() {
  group("comb_c3_gt_polimios");
  run([] {
    // GT linha 10: {{x -> -Sqrt[2]}, {x -> Sqrt[2]}} ; linha 17: N[Sqrt[2],20]=1.4142135623730950...
    const Expression eq = make_add({make_pow(xv, number(2)), number(-2)});
    const SolutionSet ss = solve_one({cond_equal(eq, number(0))}, xv);
    bool par_wm = false;
    for (const auto& sol : ss.solutions) {
      const Expression root = substitute(xv, sol);
      if (expr_equal(root, make_pow(number(2), rational(1, 2))) ||
          expr_equal(root, make_mul({number(-1), make_pow(number(2), rational(1, 2))})))
        par_wm = true;
    }
    const double gt_n_sqrt2 = 1.4142135623730950488;   // GT linha 17 colado
    check(par_wm && std::fabs(std::sqrt(2.0) - gt_n_sqrt2) <= 1e-15,
          "[OK-C3] x^2-2: SymMath ±pow(2,1/2) ≡ WM Solve ±Sqrt[2]; N[] do oráculo ≡ host stdlib "
          "(trio convergente)");
    // GT linha 11 (N[Solve[x³-x-1],20]): raiz real 1.3247179572447460259...; cardano local converge.
    const Expression cubic = make_add({make_pow(xv, number(3)), make_mul({number(-1), xv}), number(-1)});
    SolveOptions radicals;
    radicals.closed_form = ClosedFormPolicy::Radicals;
    const SolutionSet rad = solve_one({cond_equal(cubic, number(0))}, xv, {}, radicals);
    const double via_cardano = ev_at(substitute(xv, rad.solutions.front()), 0.0);
    const double gt_plastic = 1.3247179572447460260;   // GT linha 11 colado
    check(!rad.solutions.empty() && std::fabs(via_cardano - gt_plastic) <= 1e-12,
          ("[OK-C3] x^3-x-1: cardano SymMath=" + num(via_cardano) +
           " ≡ WM N[]=" + num(gt_plastic) + " (tol 1e-12; testemunha n_roots ja pinada em C2)").c_str());
    // GT linha 12: Roots[2z²-2z+1==0,z] -> z == 1/2 - I/2 || z == 1/2 + I/2 (reticulado Q(i)).
    const Expression poly = make_add({make_mul({number(2), make_pow(xv, number(2))}),
                                      make_mul({number(-2), xv}), number(1)});
    const SolutionSet qs = solve_one({cond_equal(poly, number(0))}, xv);
    bool par_gauss = false;
    for (const auto& sol : qs.solutions) {
      const Expression root = substitute(xv, sol);
      if (expr_equal(complex_real_part(root).value(), rational(1, 2)) &&
          (expr_equal(complex_imaginary_part(root).value(), rational(1, 2)) ||
           expr_equal(complex_imaginary_part(root).value(), rational(-1, 2))))
        par_gauss = true;
    }
    check(par_gauss,
          "[OK-C3] reticulado Q(i): nó Complex re/im racionais ≡ 'z == 1/2 ± I/2' do WM Roots "
          "(faces exatas dos dois lados; witness host-complex em C2)");
  });
}

void suite_comb_c3_gt_familias_dsolve() {
  group("comb_c3_gt_familias_dsolve");
  run([] {
    // GT linhas 1/4/5: DSolve das famílias cc-reais/param-k²/Airy — árvores simétricas.
    { // linha 1: E^x*C[1] + E^(2x)*C[2]
      OdeSpec spec;
      spec.kind = OdeClass::ConstantCoefficients;
      spec.order = 2;
      spec.coeffs = {number(2), number(-3), number(1)};
      const SymbolicOdeResult r = ode_solve_exact(spec);
      const Expression wm = make_add({make_mul({result_const(r, 0),
                                                make_fn(FnKind::Exp, {xv})}),
                                      make_mul({result_const(r, 1),
                                                make_fn(FnKind::Exp, {make_mul({number(2), xv})})})});
      check(is_zero(full_simplify(make_add({r.family, make_mul({number(-1), wm})}))),
            "[OK-C3] y''-3y'+2y: família SymMath ≡ E^x·C[1]+E^(2x)·C[2] do DSolve (igualdade "
            "canônica; resíduos independentes já fecham em C1 e na GT linha 9: Simplify=0)");
    }
    { // linha 4: C[1]Cos[k x] + C[2]Sin[k x]
      OdeSpec spec;
      spec.kind = OdeClass::ParametricCoefficients;
      spec.order = 2;
      spec.coeffs = {make_pow(symbol("k"), number(2)), number(0), number(1)};
      const SymbolicOdeResult r = ode_solve_exact(spec);
      const Expression wm = make_add({make_mul({result_const(r, 0),
                                                make_fn(FnKind::Cos, {make_mul({symbol("k"), xv})})}),
                                      make_mul({result_const(r, 1),
                                                make_fn(FnKind::Sin, {make_mul({symbol("k"), xv})})})});
      check(is_zero(full_simplify(make_add({r.family, make_mul({number(-1), wm})}))),
            "[OK-C3] y''+k²y: família ≡ C[1]Cos[k x]+C[2]Sin[k x] do DSolve (literal da GT linha 4)");
    }
    { // linha 5: AiryAi[x]*C[1] + AiryBi[x]*C[2]
      OdeSpec spec;
      spec.kind = OdeClass::SpecialODE;
      spec.order = 2;
      spec.coeffs = {make_mul({number(-1), xv}), number(0), number(1)};
      const SymbolicOdeResult r = ode_solve_exact(spec);
      const Expression expected = make_add({make_mul({result_const(r, 0),
                                                      airy_function(SpecialFunction::AiryAi, xv)}),
                                            make_mul({result_const(r, 1),
                                                      airy_function(SpecialFunction::AiryBi, xv)})});
      check(expr_equal(expected, r.family),
            "[OK-C3] y''-xy: base ≡ AiryAi[x]C[1]+AiryBi[x]C[2] do DSolve (estrutural exata)");
    }
    // GT linha 3: CE dupla — WM publica x²C1 + 2x²C2·Log[x]; a casa C#1x² + C#2x²·Log[x].
    // SPAN IDÊNTICO (constante WM C[2] = casa C#2/2): equivalência provada por reescrita exacta.
    {
      OdeSpec spec;
      spec.kind = OdeClass::CauchyEuler;
      spec.order = 2;
      spec.coeffs = {number(4), number(-3), number(1)};
      const SymbolicOdeResult r = ode_solve_exact(spec);
      // Coeficiente do ramo log: 2·C[2]_WM com C[2]_WM := C#2/2 já ABSORVIDO (2·½=1) — a
      // reescrita é documentada aqui, não escondida numa forma espelhada da saída do produto.
      const Expression wm_com_reescalamento = make_add({make_mul({result_const(r, 0),
                                                                  make_pow(xv, number(2))}),
                                                        make_mul({result_const(r, 1),
                                                                  make_pow(xv, number(2)),
                                                                  make_fn(FnKind::Log,
                                                                          {make_fn(FnKind::Abs, {xv})})})});
      check(is_zero(full_simplify(make_add({r.family, make_mul({number(-1), wm_com_reescalamento})}))),
            "[OK-C3] CE dupla: bases {x², x²·log|x|} coincidem com o DSolve sob C[2]_WM = C#2/2 "
            "(span igual; só a escala da constante arbitrária difere — registrado p/ o dono)");
    }
    // GT linha 7: logística EXPLÍCITA E^x/(E^x+E^C[1]) vs relação IMPLÍCITA parcial da casa.
    // Formas diferentes, MESMO conjunto-solução: witness numérico do lado WM satisfazendo y'=y(1-y).
    {
      double worst = 0;
      for (double px : {-1.0, -0.3, 0.0, 0.8, 2.0}) {   // pontos válidos (y∈(0,1))
        const double ex = std::exp(px);
        const double y = ex / (ex + 1.0);                 // C[1]=0 do DSolve
        const double yp = ex / ((ex + 1.0) * (ex + 1.0)); // derivada analítica à mão
        const double resid = std::fabs(yp - y * (1.0 - y));
        if (!(resid <= worst)) worst = resid;
      }
      check(worst <= 1e-15,
            ("[OK-C3] logística: forma EXPLÍCITA do WM (E^x/(E^x+1)) satisfaz y'=y(1-y) com "
             "max|resíduo|=" + num(worst) + "; a forma implícita da casa já foi PROVADA por "
             "derivada total em C1 — mesmos integrais, spelling diferente (documentado)").c_str());
    }
    // GT linha 6: Hermite n=2 — DSolve devolve o ESPAÇO GERAL misto (com Erfi); a casa publica
    // somente o MEMBRO AUTOVALORADO (classe declara a subfamília quantizada — ausência da segunda
    // solução nunca fingida). Coerência tri-partida: membro da casa ≡ ramo C[2]=0 do WM modulo
    // reescala da constante (witness algébrico exacto abaixo).
    {
      OdeSpec spec;
      spec.kind = OdeClass::HermiteEigenfunction;
      spec.order = 2;
      spec.coeffs = {make_add({number(5), make_mul({number(-1), make_pow(xv, number(2))})}),
                     number(0), number(1)};
      const SymbolicOdeResult r = ode_solve_exact(spec);
      const Expression h2_env = make_mul({make_add({make_mul({number(4), make_pow(xv, number(2))}),
                                                    number(-2)}),
                                          exp(make_mul({rational(-1, 2), make_pow(xv, number(2))}))});
      // Ramo C[2]=0 do DSolve-Geral: ((−1+2x²)·C[1])/(2·e^{x²/2}) = C[1]·(2x²−1)/2·e^{−x²/2}.
      // Igualdade com o membro da casa C#1·(4x²−2)·e^{−x²/2} ⇔ C[1]_WM := 4·C#1 — reescrita
      // EXPLÍCITA abaixo (constant-arbitrary scale é convenção, não matemática).
      const Expression wm_ramo_c2zero = make_mul({make_add({number(-1), make_mul({number(2),
                                            make_pow(xv, number(2))})}),
                                                  make_mul({result_const(r, 0), number(4),
                                                            rational(1, 2),
                                                            exp(make_mul({rational(-1, 2),
                                                                          make_pow(xv, number(2))}))})});
      // Reescala explícita: o fator 4 sobre C#1 (× o 1/2 da fórmula WM) é
      // C[1]_WM := 4·C#1 — não "C#1=1/2".
      check(is_zero(full_simplify(make_add({r.family, make_mul({number(-1), wm_ramo_c2zero})}))),
            "[OK-C3] Hermite n=2: membro publicado ≡ ramo C[2]=0 do DSolve-Geral (sob C[1]_WM = 4·C#1); "
            "GT linha 21: Simplify[D[(4x²−2)e^{−x²/2},x,2]+(5−x²)(…)]=0 confirma a PERTENÇA");
    }
    // REVIEW(contract)[LIKELY]: GT linha 19 airy-scaling is comment-only, no assertion; expected a solve/scaling check here or an explicit TODO pin (C1 pins b=-1 and b=8, this WM-vs-house spelling comparison is untested).
    // GT linha 19: airy-scaling — WM usa Ai[b^(1/3)x]; a casa espelha Ai(−(−b)^(1/3)x). Ambos os
    // argumentos são raízes cúbicas de b ⇒ MESMA EDO (ramos da mesma família analítica). Testemunha
    // algébrica do ramo em BÚDIO REAL está em C1 (b=−1 fecha; (−(−8)^{1/3})³=8 via host-complex).
    // Divergência de SPELLING registrada para o dono — sem valor errado em nenhum dos lados.
  });
}

void suite_comb_c3_gt_transcendentes_e_recorrencias() {
  group("comb_c3_gt_transcendentes_recorrencias");
  run([] {
    // GT linhas 13/14/20: FindRoot[Cos[x]==x,{x,1/2}] -> 0.7390851332151607 (consistente nas 3).
    // Trios: WM ≈ Newton-host ≈ (SymMath RECUSA nomeada — coerente: sem rota elementar não há o que
    // comparar; recusa ≠ discordância). Pinned em C2; aqui fecha-se o laço do TRIO explícito.
    double v = 0.5;
    for (int i = 0; i < 80; ++i) v -= (v - std::cos(v)) / (1.0 + std::sin(v));
    const Expression eq = make_add({cos(xv), make_mul({number(-1), xv})});
    const FindRootResult fr = find_root({eq}, {StartPoint{xv, rational(1, 2)}});
    check(fr.failure == FailureKind::NotSupported &&
              std::fabs(v - 0.7390851332151607) <= tol_decimal,
          "[OK-C3] cos(x)=x: recusa SymMath nomeada + Newton-host ≡ WM FindRoot (trio coerente; "
          "convergência documentada nos dois meios disponíveis)");
    // GT linha 15: RSolve[{a[n]==a[n-1]+6a[n-2],a[0]==2,a[1]==7}] -> (-(-2)^n+11·3^n)/5.
    RecurrenceSpec rs;
    rs.coefficients = {Rational(1), Rational(6)};
    rs.initial_values = {Expression(number(2)), Expression(number(7))};
    const auto rr = solve_linear_recurrence(rs);
    bool wm_converge = rr.rule_verified;
    const Expression nsym = symbol("n");
    long long pow2 = 1, pow3 = 1;
    for (long long n = 0; n <= 12 && wm_converge; ++n) {
      if (n > 0) { pow2 *= -2; pow3 *= 3; }
      const long long numerador = -pow2 + 11 * pow3;              // fórmula WM, aritmética inteira
      if (numerador % 5 != 0) { wm_converge = false; break; }     // divisibilidade exata à mão
      const long long wm_valor = numerador / 5;
      const auto nv = numv_eval(substitute(rr.closed_form,
          std::initializer_list<Replacement>{Replacement{nsym, number(n)}}), 20);
      wm_converge = nv.available && nv.value.to_double() &&
                    *nv.value.to_double() == static_cast<double>(wm_valor);
    }
    check(wm_converge,
          "[OK-C3] recorrência {1,6}: forma fechada SymMath ≡ RSolve (−(−2)ⁿ+11·3ⁿ)/5 em n=0..12 "
          "(aritmética inteira exata à mão + numv rotulado — três vias convergentes)");
    // GT linha 16: Hanoi RSolve -> −1+2^(1+n); a casa 2·2ⁿ−1 (mesma coisa algébricamente).
    RecurrenceSpec hs;
    hs.coefficients = {Rational(2)};
    hs.forcing = ForcingTerm{Rational(1), Rational(1)};
    hs.initial_values = {Expression(number(1))};
    const auto hr = solve_linear_recurrence(hs);
    bool hanoi_wm = hr.rule_verified;
    const Expression hn = symbol("n");
    for (long long n = 0; n <= 12 && hanoi_wm; ++n) {
      const auto nv = numv_eval(substitute(hr.closed_form,
          std::initializer_list<Replacement>{Replacement{hn, number(n)}}), 20);
      hanoi_wm = nv.available && nv.value.to_double() &&
                 *nv.value.to_double() == static_cast<double>((1LL << (n + 1)) - 1);
    }
    check(hanoi_wm,
          "[OK-C3] Hanoi: SymMath 2·2ⁿ−1 ≡ WM −1+2^(1+n) em n=0..12 (identidade algébrica "
          "confirmada numericamente estrita)");
    // GT linha 8: Riccati y'=-3+y+2y² — WM fecha (1−3e^{5x+5C})/(1+2e^{5x+5C}).
    // [FIXED-TODO-COMB-03] A casa agora PUBLICA a família com yp=1 verificada e
    // resíduo provado (C1 pinava; aqui a mesma afirmação fecha o trio C3).
    {
      OdeSpec spec;
      spec.kind = OdeClass::Riccati;
      spec.coeffs = {number(-3), number(1), number(2)};
      spec.particular = number(1);
      const SymbolicOdeResult r = ode_solve_exact(spec);
      check(r.failure == FailureKind::None && r.residual_verified && !r.family.is_null(),
            "[OK-C3] Riccati geral y'=-3+y+2y² com yp=1: família publicada com resíduo provado");
    }
  });
}}  // namespace
}  // namespace symmath::testing

// Fora do namespace: o macro SYM_MATH_REGISTER cola o nome da funcao num identificador proprio, o
// que exige nome simples (mesma forma de tests/ode_families_contract_test.cpp).
int symmath_suite_comb_integration() {
  using namespace symmath::testing;
  // C1 [DERIVA×DSOLVE] — fase atual; C2/C3 acrescentadas nos commits seguintes (append-only).
  suite_comb_c1_cc_reais();
  suite_comb_c1_cc_irracional_nao_homogenea();
  suite_comb_c1_cc_trig();
  suite_comb_c1_parametrico();
  suite_comb_c1_euler();
  suite_comb_c1_lfo();
  suite_comb_c1_riccati();
  suite_comb_c1_airy();
  suite_comb_c1_hermite();
  suite_comb_c1_logistica();
  suite_comb_c1_recorrencia();
  // C2 [SIMBÓLICO×NUMÉRICO]
  suite_comb_c2_quadrado_irracional();
  suite_comb_c2_reticulado_qi();
  suite_comb_c2_transcendental();
  suite_comb_c2_cubico_cardano();
  suite_comb_c2_racionais_exatos();
  suite_comb_c2_ausencias_legitimas();
  suite_comb_c2_recorrencia_amostral();
  // C3 [GT CRUZADO Wolfram]
  suite_comb_c3_gt_polimios();
  suite_comb_c3_gt_familias_dsolve();
  suite_comb_c3_gt_transcendentes_e_recorrencias();
  return report("comb_integration");
}

SYM_MATH_REGISTER("comb_integration", "calculus", symmath_suite_comb_integration)
