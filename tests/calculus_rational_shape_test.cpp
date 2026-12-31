// calculus_rational_shape -- SPRINT-2 F2 [ANALYZE-RATIONAL]: analyze_rational(f).
//
// WHY THIS FILE EXISTS (pins reais citados; docs/livros/insights_analise_escola_features.md P-A;
// S17 cap 11 -- Thm 11.8/11.12/11.16/11.21):
//   * Ex 11.13 f=(x^2-1)/(x^2-x-2): BURACO em (-1, 2/3) + assintota vertical x=2 (Thm 11.12:
//     reduzida a termos minimos decide buracoxpolo) + horizontal y=1 (graus iguais);
//   * Ex 11.9 f=(x+1)/(x^2-4): polos +/-2 com LADOS certificados por limit() lateral (Thm 11.8);
//   * Thm 11.16/(3x^2-1)/(2x^2+x) => y=3/2; grau maior => NENHUMA horizontal e RESPOSTA honesta;
//   * Ex 11.22 f=(x^2+1)/(x-1): OBLIQUA y=x+1 via divisao (Thm 11.21);
//   * Ex 11.19 f=(2x^2+x)/(x^2+1): y=2 CRUZADA em x=2 (pin ANTI-INGENUIDADE: resto x-2 tem raiz
//     racional exata; ausncia de cruzamento != presenca e vice-versa -- cada caso e PROVADO);
//   * Ex 11.2(a) x/(x^2+1): dominio todo R (discriminante negativo => sem zero real);
//   * borda honesta: denominador com raiz REAL IRRACIONAL (x^2-2) NAO enumera o polo -- flag de
//     completude nomeada, jamais palpite (I-3: ausncia informada > ausncia muda).
#include "harness.hpp"

#include <symmath/calculus/rational_shape.hpp>
#include <symmath/core/equivalence.hpp>
#include <symmath/core/format.hpp>
#include <symmath/core/proof_origin.hpp>

#include <cstring>

using namespace symmath;
using namespace symmath::testing;

namespace {

static Expression poly_x(const std::vector<long long>& asc) {
  // coeficientes ASCENDENTES inteiros -> Expression em x (construtor da casa, fold exato).
  Expression x = symbol("x");
  std::vector<Expression> terms;
  for (std::size_t k = 0; k < asc.size(); ++k) {
    if (asc[k] == 0) continue;
    if (k == 0) terms.push_back(number(asc[k]));
    else if (k == 1) terms.push_back(make_mul({number(asc[k]), x}));
    else terms.push_back(make_mul({number(asc[k]), make_pow(x, number(k))}));
  }
  if (terms.empty()) return number(0);
  return terms.size() == 1 ? terms[0] : make_add(terms);
}

static int symmath_suite_calculus_rational_shape() {
  const Expression x = symbol("x");

  scenario("ex_11_13_buraco_e_polo", [&] {
    // (x^2-1)/(x^2-x-2): Thm 11.12 decide buracoxpolo pela forma REDUZIDA.
    const RationalShapeReport r = analyze_rational(poly_x({-1, 0, 1}), poly_x({-2, -1, 1}), x);
    check(r.verdict == RationalShapeVerdict::Analyzed && r.failure == FailureKind::None,
          "Ex 11.13 analisado (premissa)");
    check(r.origin == ProofOrigin::ExactComputation,
          "anlise decidida em aritmetica exata => exact_computation");
    check(r.holes.size() == 1u, "Ex 11.13: exatamente UM buraco");
    if (!r.holes.empty()) {
      check(format(r.holes[0].location) == "-1", "buraco em x=-1 (format canonico)");
      check(format(r.holes[0].height) == "2/3", "altura do buraco p1(-1)/q1(-1)=2/3");
    }
    check(r.poles.size() == 1u, "Ex 11.13: exatamente UMA assintota vertical");
    if (!r.poles.empty()) {
      check(format(r.poles[0].location) == "2", "assintota vertical x=2");
      check(r.poles[0].multiplicity == 1u, "multiplicidade 1 no denominador reduzido");
    }
    check(r.horizontal_case == HorizontalAsymptoteCase::NonzeroConstant,
          "graus iguais => horizontal constante nao-nula (Thm 11.16)");
    check(!r.horizontal_asymptote.is_null() && format(r.horizontal_asymptote) == "1",
          "horizontal y=1 (lider 1/1)");
    check(r.slant_present == false, "sem obliqua quando h horizontal");
    // Completude: q_orig = (x+1)(x-2) fatorou completamente em racionais — TODO zero listado.
    check(r.real_root_completeness == RealRootCompleteness::CompleteRationalSplit,
          "Ex 11.13: split racional completo (residuo do scan eh constante)");
  });

  scenario("ex_11_9_polos_com_lados_certificados", [&] {
    // (x+1)/(x^2-4): polos +/-2; lados medidos por limit() FromAbove/FromBelow (Thm 11.8).
    const RationalShapeReport r = analyze_rational(poly_x({1, 1}), poly_x({-4, 0, 1}), x);
    check(r.verdict == RationalShapeVerdict::Analyzed, "Ex 11.9 analisado (premissa)");
    check(r.poles.size() == 2u, "dois polos +/-2");
    check(r.holes.empty(), "sem buracos");
    bool found_minus2 = false, found_plus2 = false;
    for (const RationalSingularity& p : r.poles) {
      if (format(p.location) == "-2") {
        found_minus2 = true;
        check(!p.side_above.is_null() && !p.side_below.is_null(),
              "lado acima/abaixo de x=-2 certificados por limit lateral");
      }
      if (format(p.location) == "2") {
        found_plus2 = true;
        check(!p.side_above.is_null() && !p.side_below.is_null(),
              "lado acima/abaixo de x=+2 certificados por limit lateral (mesma exigência de -2)");
      }
    }
    check(found_minus2 && found_plus2, "polos -2 e +2 presentes");
    check(r.horizontal_case == HorizontalAsymptoteCase::ZeroLine,
          "grau num < grau den => y=0 (Thm 11.16 parte 1)");
    check(!r.horizontal_asymptote.is_null() && format(r.horizontal_asymptote) == "0",
          "horizontal publicada y=0");
  });

  scenario("thm_11_16_horizontal_por_graus", [&] {
    // (3x^2-1)/(2x^2+x): graus iguais => y=3/2.
    const RationalShapeReport eq = analyze_rational(poly_x({-1, 0, 3}), poly_x({0, 1, 2}), x);
    check(!eq.horizontal_asymptote.is_null() && format(eq.horizontal_asymptote) == "3/2",
          "y=3/2 por razao dos lideres (Thm 11.16 parte 2)");
    // grau num > grau den+1: NEHUMA horizontal -- ausencia nomeada e RESPOSTA, nao erro.
    const RationalShapeReport gt = analyze_rational(poly_x({0, 0, 0, 1}), poly_x({-1, 1}), x);   // x^3/(x-1): m=3 > n+1=2
    check(gt.verdict == RationalShapeVerdict::Analyzed, "caso m>n+1 analisado (premissa)");
    check(gt.horizontal_case == HorizontalAsymptoteCase::NoneByDegree &&
              gt.horizontal_asymptote.is_null(),
          "m>n+1 => nenhuma horizontal (Thm 11.16 parte 3, resposta honesta)");
  });

  scenario("ex_11_22_obliqua_por_divisao", [&] {
    // (x^2+1)/(x-1): Thm 11.21 -- obliqua y=x+1 via divisao polinomial exata.
    const RationalShapeReport r = analyze_rational(poly_x({1, 0, 1}), poly_x({-1, 1}), x);
    check(r.slant_present, "obliqua presente (m=n+1)");
    // Comparacao STRUCTURAL via equivalent() (prova simbolica da casa): a forma publicada e
    // add(1,x) canonica; a equivalencia com x+1 e o contrato matematico do pin.
    check(!r.slant_asymptote.is_null() &&
              equivalent(r.slant_asymptote, make_add({x, number(1)})),
          "Ex 11.22: obliqua y=x+1 PROVADA por equivalent()");
    check(r.poles.size() == 1u && format(r.poles[0].location) == "1", "polo x=1");
    // resto da divisao = 2 => resto/q nunca vale 0: SEM cruzamento (provado, nao presumido).
    check(r.crossings.empty(), "resto constante != 0 => nenhuma cruzamento da assintota");
    check(r.real_root_completeness == RealRootCompleteness::CompleteRationalSplit,
          "Ex 11.22: x-1 linear com raiz enumerada => split completo");
  });

  scenario("ex_11_19_assintota_cruzada_anti_ingenuidade", [&] {
    // (2x^2+x)/(x^2+1): y=2 e o GRFICO CRUZA a assintota em x=2 (resto x-2).
    const RationalShapeReport r = analyze_rational(poly_x({0, 1, 2}), poly_x({1, 0, 1}), x);
    check(!r.horizontal_asymptote.is_null() && format(r.horizontal_asymptote) == "2",
          "Ex 11.19: horizontal y=2");
    check(r.crossings.size() == 1u && format(r.crossings[0]) == "2",
          "cruzamento PROVADO em x=2 (raiz racional exata do resto x-2)");
    // Sem zero real no denominador (discriminante -4): dominio todo R (Ex 11.2a spirit).
    check(r.poles.empty() && r.real_root_completeness == RealRootCompleteness::CompleteNoRealRoots,
          "x^2+1 sem zero real PROVADO (discriminante<0) => dominio todo R");
  });

  scenario("ex_11_2_dominio_todo_real", [&] {
    const RationalShapeReport r = analyze_rational(poly_x({0, 1}), poly_x({1, 0, 1}), x);
    check(r.poles.empty() && r.holes.empty(), "x/(x^2+1): nenhum polo nem buraco");
    check(r.horizontal_case == HorizontalAsymptoteCase::ZeroLine, "y=0");
    check(r.real_root_completeness == RealRootCompleteness::CompleteNoRealRoots,
          "completude: discriminante negativo fecha sem zero real");
  });

  scenario("irracional_real_nao_enumerado_ausencia_nomeada", [&] {
    // 1/(x^2-2): polos REAIS em +/-sqrt2 existem mas nao sao racionais -- a varredura NAO pode
    // publicar completa; a flag diz que existe zero real irracional (I-3).
    const RationalShapeReport r = analyze_rational(number(1), poly_x({-2, 0, 1}), x);
    check(r.poles.empty(), "nenhum polo RACIONAL listado (nao inventa raiz sqrt2)");
    check(r.real_root_completeness == RealRootCompleteness::IrrationalRealRootsExist,
          "flag honesta: existe zero real irracional, fora da enumeracao racional");
  });

  scenario("residual_quadratico_sem_raiz_real", [&] {
    // 1/((x-1)(2x^2+1)): residual 2x^2+1 tem discriminante -8 < 0. O discriminante
    // deve vir do RESIDUAL, nao de q1 (que aqui ainda e o denominador completo).
    const RationalShapeReport r = analyze_rational(number(1), poly_x({-1, 1, -2, 2}), x);
    check(r.verdict == RationalShapeVerdict::Analyzed, "1/((x-1)(2x^2+1)) analisado (premissa)");
    check(r.real_root_completeness == RealRootCompleteness::CompleteNoRealRoots,
          "residual 2x^2+1: discriminante -8 => CompleteNoRealRoots");
    check(r.poles.size() == 1u && format(r.poles[0].location) == "1",
          "unico polo racional em x=1");
    // Mesma completude com o fator quadratico CANCELADO: (2x^2+1)/((x-1)(2x^2+1))
    // reduz a denominador x-1 (grau < 2) — q1[2] estaria fora dos limites.
    const RationalShapeReport cancelled =
        analyze_rational(poly_x({1, 0, 2}), poly_x({-1, 1, -2, 2}), x);
    check(cancelled.real_root_completeness == RealRootCompleteness::CompleteNoRealRoots,
          "(2x^2+1)/((x-1)(2x^2+1)): residual 2x^2+1 => CompleteNoRealRoots (sem q1[2])");
  });

  scenario("recusa_forma_fora_da_familia", [&] {
    // Entrada que nao e quociente polynomial univariado: recusa NOMEADA tipada.
    const RationalShapeReport r = analyze_rational(sin(x) / x, x);
    check(r.verdict == RationalShapeVerdict::NotARationalRatio,
          "sin(x)/x recusa NotARationalRatio (canal tipado, append-only)");
    check(r.origin == ProofOrigin::Unverified, "recusa nao fecha origem de prova");
  });

  scenario("literais_canonicos_status", [&] {
    check(std::strcmp(rational_shape_verdict_name(RationalShapeVerdict::Analyzed), "analyzed") == 0,
          "literal 'analyzed'");
    check(std::strcmp(rational_shape_verdict_name(RationalShapeVerdict::NotARationalRatio),
                      "not_a_rational_ratio") == 0,
          "literal 'not_a_rational_ratio'");
    check(std::strcmp(rational_shape_verdict_name(RationalShapeVerdict::OutOfBudget), "out_of_budget") == 0,
          "literal 'out_of_budget'");
    check(std::strcmp(horizontal_asymptote_case_name(HorizontalAsymptoteCase::Unmeasured), "unmeasured") == 0,
          "literal 'unmeasured'");
    check(std::strcmp(horizontal_asymptote_case_name(HorizontalAsymptoteCase::ZeroLine), "zero_line") == 0,
          "literal 'zero_line'");
    check(std::strcmp(horizontal_asymptote_case_name(HorizontalAsymptoteCase::NonzeroConstant),
                      "nonzero_constant") == 0,
          "literal 'nonzero_constant'");
    check(std::strcmp(horizontal_asymptote_case_name(HorizontalAsymptoteCase::NoneByDegree),
                      "none_by_degree") == 0,
          "literal 'none_by_degree'");
    check(std::strcmp(horizontal_asymptote_case_name(HorizontalAsymptoteCase::SlantReplaces),
                      "slant_replaces") == 0,
          "literal 'slant_replaces'");
    check(std::strcmp(real_root_completeness_name(RealRootCompleteness::Unknown), "unknown") == 0,
          "literal 'unknown'");
    check(std::strcmp(real_root_completeness_name(RealRootCompleteness::CompleteRationalSplit),
                      "complete_rational_split") == 0,
          "literal 'complete_rational_split'");
    check(std::strcmp(real_root_completeness_name(RealRootCompleteness::CompleteNoRealRoots),
                      "complete_no_real_roots") == 0,
          "literal 'complete_no_real_roots'");
    check(std::strcmp(real_root_completeness_name(RealRootCompleteness::IrrationalRealRootsExist),
                      "irrational_real_roots_exist") == 0,
          "literal 'irrational_real_roots_exist'");
    check(std::string(real_root_completeness_name(RealRootCompleteness::ResidualOutOfScanScope)) ==
              "residual_out_of_scan_scope",
          "literal 'residual_out_of_scan_scope'");
  });

  scenario("ramais_residuais_e_recusas", [&] {
  const Expression x = symbol("x");
  const Expression y = symbol("y");
  // Denominador com residual cúbico irredutível (x^3-x-1): fora do escopo de varredura.
  const RationalShapeReport cubic = analyze_rational(number(1), make_add({make_pow(x, number(3)), make_mul({number(-1), x}), number(-1)}), x);
  check(cubic.verdict == RationalShapeVerdict::Analyzed &&
            cubic.real_root_completeness == RealRootCompleteness::ResidualOutOfScanScope,
        "1/(x^3-x-1): residual cúbico => ResidualOutOfScanScope (ausência nomeada)");
  // Numerador de grau maior que o denominador: nenhuma assíntota horizontal (NoneByDegree).
  // REVIEW(contract)[LIKELY]: x^2/1 check -> comment says m>n, but NoneByDegree requires m>n+1 (m=n+1 would be slant); test passes for this input, comment would mislead a reader editing it to m=n+1.
  const RationalShapeReport by_degree = analyze_rational(make_pow(x, number(2)), number(1), x);
  check(by_degree.horizontal_case == HorizontalAsymptoteCase::NoneByDegree,
        "x^2/1: m>n => NoneByDegree (honesto)");
  // Recusas de forma: denominador transcendente e forma multivariada.
  check(analyze_rational(number(1), sin(x), x).verdict == RationalShapeVerdict::NotARationalRatio,
        "1/sin(x) recusa NotARationalRatio (denominador transcendente)");
  check(analyze_rational(make_add({x, y}), number(1), x).verdict == RationalShapeVerdict::NotARationalRatio,
        "(x+y)/1 recusa NotARationalRatio (multivariada)");
  check(analyze_rational(exp(x), number(1), x).verdict == RationalShapeVerdict::NotARationalRatio,
        "exp(x)/1 recusa NotARationalRatio (numerador transcendente)");
  });

  return report("rational_shape: analyze_rational fecha os pins do S17 cap 11");
}

}  // namespace

SYM_MATH_REGISTER("calculus_rational_shape", "calculus", symmath_suite_calculus_rational_shape)