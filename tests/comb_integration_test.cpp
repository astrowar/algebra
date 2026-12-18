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
//     oráculo (tmp/comb_gt.wl → tmp/comb_gt_out.txt, literals colados AQUI como texto medido — nunca
//     recalculados pelo produto) vs avaliação numérica independente do host (stdlib M1). Convergência
//     dos três ou recusa nomeada consistente; divergências só-três-vias documentadas no topo.
//
// CLASSIFICAÇÃO (padrão campanha): OK → assert pleno; comportamento divergente do esperado →
// [BUG-COMB-nn] characterization VERDE (o erro silencioso continua sendo silêncio — destaque);
// gaps-de-capacidade medidos → [TODO-COMB-nn] comentados. ZERO edição de src/include/tests existentes
// (campanha REGISTRA; correção depois por arbitragem do dono). Suíte append-only registrada no
// binário symmath_math_calculus (ctest math_calculus) via target_sources — mesma regra do DAS-001.
//
// RESULTADOS DA CAMPANHA (medidos em sondas tmp/comb_c1*_probe.cpp, tmp/comb_c2*_probe.cpp,
// tmp/comb_misc_probe.cpp; oráculo tmp/comb_gt.wl):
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
//   * [TODO-COMB-03] Riccati GENERAL: o oráculo dá forma fechada p/ y'=−3+y+2y² (GT linha 8); a casa
//     devolve ResourceLimit mesmo com PARTICULAR verificada (yp=1, resíduo zero à mão). Rota RIC03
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
const Assumptions hyp_y_x = assumptions({function_of(yv, xv)});   // canal FunctionOf(y,x)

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
  switch (e.type()) {
    case NodeType::Rational: {
      auto r = e.try_rational();
      if (!r) return NAN;
      return std::atof(r->numerator().to_decimal().c_str()) /
             std::atof(r->denominator().to_decimal().c_str());
    }
    case NodeType::Numeric: return e.numeric_payload();
    case NodeType::Symbol:  return pt;
    case NodeType::Add: { double sum = 0; for (const auto& k : e.args()) sum += ev_at(k, pt); return sum; }
    case NodeType::Mul: { double prod = 1; for (const auto& k : e.args()) prod *= ev_at(k, pt); return prod; }
    case NodeType::Pow: {
      const auto a = e.args();
      return a.size() == 2 ? std::pow(ev_at(a[0], pt), ev_at(a[1], pt)) : NAN;
    }
    case NodeType::Fn: {
      const auto a = e.args();
      if (a.empty()) return NAN;
      switch (e.fn_kind()) {
        case FnKind::Exp: return std::exp(ev_at(a[0], pt));
        case FnKind::Sin: return std::sin(ev_at(a[0], pt));
        case FnKind::Cos: return std::cos(ev_at(a[0], pt));
        case FnKind::Log: return std::log(ev_at(a[0], pt));
        default: return NAN;   // transcendentais fora do catálogo local: ausência honesta
      }
    }
    default: return NAN;
  }
}

double rat_to_double(const Rational& r) {
  return std::atof(r.numerator().to_decimal().c_str()) /
         std::atof(r.denominator().to_decimal().c_str());
}

std::string fmt(const Expression& e) { return format(e); }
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
    check(!g.simp && !g.full,
          "[BUG-COMB-01][CHARACTERIZATION] resíduo com RAIZAIS não dobra simbolicamente "
          "(medido: simplify!=0 e full_simplify!=0 despite r^2-3.5r+2=0 nas raízes)");
    // Veredito matemático por WITNESS numérico independente (C#=1; pontos semiabertos arbitrários).
    const Expression resid = fix_constants(linear_residue(r, spec), r.constants);
    const double worst = worst_abs(resid, {-1.3, -0.1, 0.37, 1.0, 2.5});
    check(worst <= 1e-9,
          ("[OK-C1] witness fecha: max|resíduo| = " + num(worst) +
           " <= 1e-9 em 5 pontos (C#=1) — verificação independente do portão simbólico").c_str());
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
      check(!g.simp && !g.full,
            "[BUG-COMB-01][CHARACTERIZATION] cadeia de radical pow(c,1/2) não dobra no resíduo "
            "(c=k e c=sin(2k) medidos; r²+c=0 vale nas raízes ±i·sqrt(c))");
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
    check(!g.simp && !g.full,
          "[BUG-COMB-01][CHARACTERIZATION] resíduo NON-FECHADO: a família traz exp(mul(-2,x)) (do qx) "
          "enquanto a derivação produz exp(mul(-1,mul(2,x))) — mesmo valor, spelling diferente que o "
          "full_simplify NÃO une (medido; cancelamento algébrico restante seria zero exato)");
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
    // GAP MEDIDO [TODO-COMB-03]: y'=−3+y+2y² com yp=1 VERIFICADA à mão (−3+1+2=0) cai em
    // ResourceLimit; o oráculo dá forma fechada (GT WL linha 8: (1−3e^{5x+5C})/(1+2e^{5x+5C})).
    OdeSpec spec;
    spec.kind = OdeClass::Riccati;
    spec.coeffs = {number(-3), number(1), number(2)};
    spec.particular = number(1);
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.family.is_null(), "[CHARACTERIZATION] recusa não carrega família (ausencia != palpite)");
    check(r.failure == FailureKind::ResourceLimit,
          "[TODO-COMB-03][CHARACTERIZATION] Riccati geral com yp verificada: ResourceLimit medido "
          "(rota z=y−yp/w=1/z não fechou a primitiva) enquanto DSolve publica forma fechada");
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
    acc = special_derivative(acc, xv);
    acc = special_derivative(acc, xv);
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
    Expression acc = special_derivative(special_derivative(r.family, xv), xv);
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
    Expression acc = special_derivative(special_derivative(r.family, xv), xv);
    const Expression resid = make_add({acc, make_mul({make_mul({make_mul({number(-1), number(8)}), xv}),
                                                      r.family})});
    const GateVerdict g = gate_residual(resid);
    check(!g.simp && !g.full,
          "[BUG-COMB-01][CHARACTERIZATION] dobra de raiz cúbica ausente: pow(pow(-8,1/3),…) não colapsa "
          "em b=8 (medido) — veredicto via GT+álgebra: WM linha 22 Simplify[D²Ai[c·x]−8x·Ai[c·x]]=0 "
          "com c=−(−8)^{1/3}; e (−(−8)^{1/3})³=8 à mão");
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

}  // namespace
}  // namespace symmath::testing

// Fora do namespace: o macro SYM_MATH_REGISTER cola o nome da funcao num identificador proprio, o
// que exige nome simples (mesma forma de tests/ode_families_contract_test.cpp).
int symmath_suite_comb_integration() {
  using namespace symmath::testing;
  // C1 [DERIVA×DSOLVE] — fase atual; C2/C3 acrescentadas nos commits seguintes (append-only).
  suite_comb_c1_cc_reais();
  suite_comb_c1_cc_trig();
  suite_comb_c1_parametrico();
  suite_comb_c1_euler();
  suite_comb_c1_lfo();
  suite_comb_c1_riccati();
  suite_comb_c1_airy();
  suite_comb_c1_hermite();
  suite_comb_c1_logistica();
  suite_comb_c1_recorrencia();
  return report("comb_integration");
}

SYM_MATH_REGISTER("comb_integration", "calculus", symmath_suite_comb_integration)
